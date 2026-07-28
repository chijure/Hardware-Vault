#include "platform/windows_inventory.h"
#include "i18n/i18n.h"

#define _WIN32_DCOM
#include <windows.h>
#include <wbemidl.h>

#include <algorithm>
#include <chrono>
#include <cwctype>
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

std::wstring clean_value(std::wstring value) {
    value = trim(std::move(value));
    std::wstring lower = value;
    std::transform(lower.begin(), lower.end(), lower.begin(), [](wchar_t ch) {
        return static_cast<wchar_t>(std::towlower(ch));
    });
    constexpr const wchar_t* invalid_values[] = {
        L"to be filled by o.e.m.", L"default string", L"system serial number",
        L"unknown", L"none", L"not applicable", L"n/a", L"00000000",
        L"0000000000000000", L"ffffffff",
    };
    for (const auto* invalid : invalid_values) {
        if (lower == invalid) return {};
    }
    return value;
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

std::wstring format_bytes(const std::wstring& value) {
    if (value.empty()) return {};
    wchar_t* end = nullptr;
    const unsigned long long bytes = _wcstoui64(value.c_str(), &end, 10);
    if (end == value.c_str() || *end != L'\0') return value;

    constexpr unsigned long long gib = 1024ULL * 1024ULL * 1024ULL;
    constexpr unsigned long long mib = 1024ULL * 1024ULL;
    std::wostringstream output;
    if (bytes >= gib) {
        const double amount = static_cast<double>(bytes) / static_cast<double>(gib);
        output << std::fixed << std::setprecision(amount < 10.0 ? 1 : 0) << amount << L" GB";
    } else if (bytes >= mib) {
        output << (bytes / mib) << L" MB";
    } else {
        output << bytes << L" bytes";
    }
    return output.str();
}

std::wstring friendly_detail(const std::wstring& label, const std::wstring& value) {
    std::wstring display_label = label;
    if (i18n::language() == i18n::Language::english) {
        if (label == L"Versión" || label == L"Version") display_label = L"Version";
        else if (label == L"Núcleos") display_label = L"Cores";
        else if (label == L"Procesadores lógicos") display_label = L"Logical processors";
        else if (label.starts_with(L"Capacidad")) display_label = L"Capacity (bytes)";
        else if (label == L"Velocidad (MHz)") display_label = L"Speed (MHz)";
        else if (label == L"Interfaz") display_label = L"Interface";
        else if (label == L"Fecha") display_label = L"Date";
        else if (label == L"Identificador técnico") display_label = L"Technical identifier";
        else if (label == L"Carga estimada (%)") display_label = L"Estimated charge (%)";
        else if (label == L"Estado") display_label = L"Status";
        else if (label.starts_with(L"Memoria")) display_label = L"Memory (bytes)";
        else if (label == L"Controlador") display_label = L"Driver";
    }
    if (display_label.find(L"(bytes)") != std::wstring::npos) {
        std::wstring clean_label = display_label;
        const auto suffix = clean_label.find(L" (bytes)");
        if (suffix != std::wstring::npos) clean_label.erase(suffix);
        return clean_label + L": " + format_bytes(value);
    }
    if ((label == L"Fecha" || display_label == L"Date") && value.size() >= 8) {
        return display_label + L": " + value.substr(0, 4) + L"-" + value.substr(4, 2) + L"-" + value.substr(6, 2);
    }
    return display_label + L": " + value;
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
        result += friendly_detail(label, value);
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
        error = i18n::select(L"Windows no permitió consultar este tipo de componente.",
                             L"Windows did not allow this component type to be queried.");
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
        component.slot = clean_value(property(object.get(), definition.slot_property));
        component.manufacturer = clean_value(property(object.get(), definition.manufacturer_property));
        component.model = clean_value(property(object.get(), definition.model_property));
        component.serial = clean_value(property(object.get(), definition.serial_property));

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
        result.error = i18n::select(L"No se pudo iniciar el servicio de inventario de Windows.",
                                    L"The Windows inventory service could not be started.");
        return result;
    }

    const HRESULT security_result = CoInitializeSecurity(
        nullptr, -1, nullptr, nullptr, RPC_C_AUTHN_LEVEL_DEFAULT,
        RPC_C_IMP_LEVEL_IMPERSONATE, nullptr, EOAC_NONE, nullptr);
    if (FAILED(security_result) && security_result != RPC_E_TOO_LATE) {
        result.error = i18n::select(L"Windows no permitió preparar una consulta segura del hardware.",
                                    L"Windows could not prepare a secure hardware query.");
        if (uninitialize) CoUninitialize();
        return result;
    }

    IWbemLocator* raw_locator = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_WbemLocator, nullptr, CLSCTX_INPROC_SERVER,
                                  IID_IWbemLocator, reinterpret_cast<void**>(&raw_locator));
    if (FAILED(hr)) {
        result.error = i18n::select(L"No se encontró el servicio WMI de Windows.",
                                    L"The Windows WMI service was not found.");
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
        result.error = i18n::select(L"No fue posible leer la información del equipo mediante WMI.",
                                    L"The computer information could not be read through WMI.");
        locator.reset();
        if (uninitialize) CoUninitialize();
        return result;
    }
    ComPtr<IWbemServices> services(raw_services);

    hr = CoSetProxyBlanket(services.get(), RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, nullptr,
                           RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE, nullptr, EOAC_NONE);
    if (FAILED(hr)) {
        result.error = i18n::select(L"Windows rechazó el acceso de lectura al inventario.",
                                    L"Windows denied read access to the inventory.");
        services.reset();
        locator.reset();
        if (uninitialize) CoUninitialize();
        return result;
    }

    const std::vector<QueryDefinition> queries = {
        {L"SELECT UUID,Vendor,Name,IdentifyingNumber,Version FROM Win32_ComputerSystemProduct",
         L"Identidad del equipo", L"UUID", L"Vendor", L"Name", L"IdentifyingNumber",
         {{L"UUID", L"UUID"}, {L"Versión", L"Version"}}},
        {L"SELECT DeviceID,Manufacturer,Name,ProcessorId,NumberOfCores,NumberOfLogicalProcessors FROM Win32_Processor",
         L"Procesador", L"DeviceID", L"Manufacturer", L"Name", L"SerialNumber",
         {{L"Identificador técnico", L"ProcessorId"}, {L"Núcleos", L"NumberOfCores"},
          {L"Procesadores lógicos", L"NumberOfLogicalProcessors"}}},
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
         L"Batería", L"DeviceID", L"Manufacturer", L"Name", L"SerialNumber",
         {{L"Identificador técnico", L"PNPDeviceID"}, {L"Carga estimada (%)", L"EstimatedChargeRemaining"},
          {L"Estado", L"Status"}}},
        {L"SELECT DeviceID,AdapterCompatibility,Name,PNPDeviceID,AdapterRAM,DriverVersion FROM Win32_VideoController",
         L"Gráficos", L"DeviceID", L"AdapterCompatibility", L"Name", L"SerialNumber",
         {{L"Identificador técnico", L"PNPDeviceID"}, {L"Memoria (bytes)", L"AdapterRAM"},
          {L"Controlador", L"DriverVersion"}}},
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
        result.error = first_warning.empty()
            ? i18n::select(L"No se encontraron componentes para guardar.", L"No components were found to save.")
            : first_warning;
    }
    services.reset();
    locator.reset();
    if (uninitialize) CoUninitialize();
    return result;
}

}  // namespace hv
