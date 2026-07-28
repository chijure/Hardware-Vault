#include "platform/windows_inventory.h"

#define _WIN32_DCOM
#include <windows.h>
#include <wbemidl.h>

#include <chrono>
#include <iomanip>
#include <memory>
#include <sstream>
#include <vector>

namespace hv {
namespace {

template <typename T>
struct ComReleaser {
    void operator()(T* value) const noexcept {
        if (value != nullptr) {
            value->Release();
        }
    }
};

template <typename T>
using ComPtr = std::unique_ptr<T, ComReleaser<T>>;

std::wstring trim(std::wstring value) {
    const auto first = value.find_first_not_of(L" \t\r\n\0", 0);
    if (first == std::wstring::npos) {
        return {};
    }
    const auto last = value.find_last_not_of(L" \t\r\n\0");
    return value.substr(first, last - first + 1);
}

std::wstring variant_to_string(const VARIANT& value) {
    if (value.vt == VT_NULL || value.vt == VT_EMPTY) {
        return {};
    }
    if (value.vt == VT_BSTR && value.bstrVal != nullptr) {
        return trim(value.bstrVal);
    }

    VARIANT converted;
    VariantInit(&converted);
    if (SUCCEEDED(VariantChangeType(&converted, &value, 0, VT_BSTR)) && converted.bstrVal != nullptr) {
        const std::wstring result = trim(converted.bstrVal);
        VariantClear(&converted);
        return result;
    }
    VariantClear(&converted);
    return {};
}

std::wstring property(IWbemClassObject* object, const wchar_t* name) {
    VARIANT value;
    VariantInit(&value);
    if (FAILED(object->Get(name, 0, &value, nullptr, nullptr))) {
        return {};
    }
    const std::wstring result = variant_to_string(value);
    VariantClear(&value);
    return result;
}

std::wstring current_timestamp() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t value = std::chrono::system_clock::to_time_t(now);
    std::tm local{};
    localtime_s(&local, &value);
    std::wostringstream output;
    output << std::put_time(&local, L"%Y-%m-%d %H:%M:%S");
    return output.str();
}

std::wstring computer_name() {
    wchar_t name[MAX_COMPUTERNAME_LENGTH + 1]{};
    DWORD size = MAX_COMPUTERNAME_LENGTH + 1;
    return GetComputerNameW(name, &size) ? std::wstring(name, size) : L"Este equipo";
}

std::wstring architecture_name() {
#if defined(_M_ARM64)
    return L"ARM64";
#elif defined(_M_X64)
    return L"x64";
#elif defined(_M_IX86)
    return L"x86";
#else
    return L"desconocida";
#endif
}

std::wstring join_details(const std::vector<std::pair<std::wstring, std::wstring>>& values) {
    std::wstring result;
    for (const auto& [label, value] : values) {
        if (value.empty()) {
            continue;
        }
        if (!result.empty()) {
            result += L"; ";
        }
        result += label + L": " + value;
    }
    return result;
}

struct QueryDefinition {
    const wchar_t* query;
    const wchar_t* type;
    const wchar_t* slot_property;
    const wchar_t* manufacturer_property;
    const wchar_t* model_property;
    const wchar_t* serial_property;
    std::vector<std::pair<const wchar_t*, const wchar_t*>> detail_properties;
};

bool append_query(IWbemServices* services, const QueryDefinition& definition,
                  std::vector<Component>& components, std::wstring& error) {
    IEnumWbemClassObject* raw_enumerator = nullptr;
    BSTR language = SysAllocString(L"WQL");
    BSTR query = SysAllocString(definition.query);
    const HRESULT query_result = services->ExecQuery(
        language, query,
        WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY, nullptr, &raw_enumerator);
    SysFreeString(language);
    SysFreeString(query);
    if (FAILED(query_result)) {
        error = L"Windows no permitio consultar " + std::wstring(definition.type) + L".";
        return false;
    }
    ComPtr<IEnumWbemClassObject> enumerator(raw_enumerator);

    ULONG returned = 0;
    while (true) {
        IWbemClassObject* raw_object = nullptr;
        const HRESULT next_result = enumerator->Next(WBEM_INFINITE, 1, &raw_object, &returned);
        if (FAILED(next_result) || returned == 0) {
            break;
        }
        ComPtr<IWbemClassObject> object(raw_object);

        Component component;
        component.type = definition.type;
        component.slot = property(object.get(), definition.slot_property);
        component.manufacturer = property(object.get(), definition.manufacturer_property);
        component.model = property(object.get(), definition.model_property);
        component.serial = property(object.get(), definition.serial_property);

        std::vector<std::pair<std::wstring, std::wstring>> details;
        for (const auto& [label, property_name] : definition.detail_properties) {
            details.emplace_back(label, property(object.get(), property_name));
        }
        component.details = join_details(details);

        if (component.slot.empty()) {
            component.slot = std::to_wstring(components.size());
        }
        components.push_back(std::move(component));
    }
    return true;
}

}  // namespace

CollectionResult collect_windows_inventory() {
    CollectionResult result;
    result.snapshot.created_at = current_timestamp();
    result.snapshot.computer_name = computer_name();
    result.snapshot.architecture = architecture_name();

    const HRESULT init_result = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    const bool uninitialize = SUCCEEDED(init_result);
    if (FAILED(init_result) && init_result != RPC_E_CHANGED_MODE) {
        result.error = L"No se pudo iniciar el servicio de inventario de Windows.";
        return result;
    }

    const HRESULT security_result = CoInitializeSecurity(
        nullptr, -1, nullptr, nullptr, RPC_C_AUTHN_LEVEL_DEFAULT,
        RPC_C_IMP_LEVEL_IMPERSONATE, nullptr, EOAC_NONE, nullptr);
    if (FAILED(security_result) && security_result != RPC_E_TOO_LATE) {
        result.error = L"Windows no permitio preparar una consulta segura del hardware.";
        if (uninitialize) CoUninitialize();
        return result;
    }

    IWbemLocator* raw_locator = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_WbemLocator, nullptr, CLSCTX_INPROC_SERVER,
                                  IID_IWbemLocator, reinterpret_cast<void**>(&raw_locator));
    if (FAILED(hr)) {
        result.error = L"No se encontro el servicio WMI de Windows.";
        if (uninitialize) CoUninitialize();
        return result;
    }
    ComPtr<IWbemLocator> locator(raw_locator);

    IWbemServices* raw_services = nullptr;
    BSTR namespace_path = SysAllocString(L"ROOT\\CIMV2");
    hr = locator->ConnectServer(namespace_path, nullptr, nullptr, nullptr, 0,
                                nullptr, nullptr, &raw_services);
    SysFreeString(namespace_path);
    if (FAILED(hr)) {
        result.error = L"No fue posible leer la informacion del equipo mediante WMI.";
        locator.reset();
        if (uninitialize) CoUninitialize();
        return result;
    }
    ComPtr<IWbemServices> services(raw_services);

    hr = CoSetProxyBlanket(services.get(), RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, nullptr,
                           RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE, nullptr, EOAC_NONE);
    if (FAILED(hr)) {
        result.error = L"Windows rechazo el acceso de lectura al inventario.";
        services.reset();
        locator.reset();
        if (uninitialize) CoUninitialize();
        return result;
    }

    const std::vector<QueryDefinition> queries = {
        {L"SELECT DeviceID,Manufacturer,Name,ProcessorId,NumberOfCores,NumberOfLogicalProcessors FROM Win32_Processor",
         L"Procesador", L"DeviceID", L"Manufacturer", L"Name", L"ProcessorId",
         {{L"Nucleos", L"NumberOfCores"}, {L"Procesadores logicos", L"NumberOfLogicalProcessors"}}},
        {L"SELECT DeviceLocator,Manufacturer,PartNumber,SerialNumber,Capacity,Speed FROM Win32_PhysicalMemory",
         L"Memoria RAM", L"DeviceLocator", L"Manufacturer", L"PartNumber", L"SerialNumber",
         {{L"Capacidad (bytes)", L"Capacity"}, {L"Velocidad (MHz)", L"Speed"}}},
        {L"SELECT DeviceID,Manufacturer,Model,SerialNumber,Size,InterfaceType FROM Win32_DiskDrive",
         L"Almacenamiento", L"DeviceID", L"Manufacturer", L"Model", L"SerialNumber",
         {{L"Capacidad (bytes)", L"Size"}, {L"Interfaz", L"InterfaceType"}}},
        {L"SELECT Tag,Manufacturer,Product,SerialNumber,Version FROM Win32_BaseBoard",
         L"Placa base", L"Tag", L"Manufacturer", L"Product", L"SerialNumber", {{L"Version", L"Version"}}},
        {L"SELECT Name,Manufacturer,SMBIOSBIOSVersion,SerialNumber,ReleaseDate FROM Win32_BIOS",
         L"BIOS", L"Name", L"Manufacturer", L"SMBIOSBIOSVersion", L"SerialNumber",
         {{L"Fecha", L"ReleaseDate"}}},
        {L"SELECT DeviceID,Name,Manufacturer,PNPDeviceID,EstimatedChargeRemaining,Status FROM Win32_Battery",
         L"Bateria", L"DeviceID", L"Manufacturer", L"Name", L"PNPDeviceID",
         {{L"Carga estimada (%)", L"EstimatedChargeRemaining"}, {L"Estado", L"Status"}}},
        {L"SELECT DeviceID,AdapterCompatibility,Name,PNPDeviceID,AdapterRAM,DriverVersion FROM Win32_VideoController",
         L"Graficos", L"DeviceID", L"AdapterCompatibility", L"Name", L"PNPDeviceID",
         {{L"Memoria (bytes)", L"AdapterRAM"}, {L"Controlador", L"DriverVersion"}}},
    };

    std::wstring first_warning;
    for (const auto& query : queries) {
        std::wstring query_error;
        if (!append_query(services.get(), query, result.snapshot.components, query_error) && first_warning.empty()) {
            first_warning = std::move(query_error);
        }
    }

    result.success = !result.snapshot.components.empty();
    if (!result.success) {
        result.error = first_warning.empty() ? L"No se encontraron componentes para guardar." : first_warning;
    }
    services.reset();
    locator.reset();
    if (uninitialize) CoUninitialize();
    return result;
}

}  // namespace hv
