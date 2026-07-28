#include "storage/repository.h"
#include "i18n/i18n.h"

#include <windows.h>
#include <shlobj.h>

#include <fstream>
#include <sstream>
#include <vector>

namespace hv {
namespace {

std::string to_utf8(const std::wstring& value) {
    if (value.empty()) return {};
    const int size = WideCharToMultiByte(CP_UTF8, 0, value.data(), static_cast<int>(value.size()),
                                         nullptr, 0, nullptr, nullptr);
    std::string output(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, value.data(), static_cast<int>(value.size()),
                        output.data(), size, nullptr, nullptr);
    return output;
}

std::wstring from_utf8(const std::string& value) {
    if (value.empty()) return {};
    const int size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
                                         static_cast<int>(value.size()), nullptr, 0);
    if (size <= 0) return {};
    std::wstring output(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
                        static_cast<int>(value.size()), output.data(), size);
    return output;
}

std::string encode(const std::wstring& value) {
    const std::string utf8 = to_utf8(value);
    constexpr char hex[] = "0123456789ABCDEF";
    std::string output;
    output.reserve(utf8.size());
    for (const unsigned char ch : utf8) {
        if (ch == '%' || ch == '\t' || ch == '\r' || ch == '\n') {
            output.push_back('%');
            output.push_back(hex[(ch >> 4) & 0x0F]);
            output.push_back(hex[ch & 0x0F]);
        } else {
            output.push_back(static_cast<char>(ch));
        }
    }
    return output;
}

int hex_value(char value) {
    if (value >= '0' && value <= '9') return value - '0';
    if (value >= 'A' && value <= 'F') return value - 'A' + 10;
    if (value >= 'a' && value <= 'f') return value - 'a' + 10;
    return -1;
}

std::wstring decode(const std::string& value) {
    std::string bytes;
    bytes.reserve(value.size());
    for (std::size_t index = 0; index < value.size(); ++index) {
        if (value[index] == '%' && index + 2 < value.size()) {
            const int high = hex_value(value[index + 1]);
            const int low = hex_value(value[index + 2]);
            if (high >= 0 && low >= 0) {
                bytes.push_back(static_cast<char>((high << 4) | low));
                index += 2;
                continue;
            }
        }
        bytes.push_back(value[index]);
    }
    return from_utf8(bytes);
}

std::vector<std::string> split_tabs(const std::string& line) {
    std::vector<std::string> fields;
    std::size_t start = 0;
    while (true) {
        const auto separator = line.find('\t', start);
        fields.push_back(line.substr(start, separator - start));
        if (separator == std::string::npos) break;
        start = separator + 1;
    }
    return fields;
}

bool write_snapshot(const std::filesystem::path& path, const Snapshot& snapshot, std::wstring& error) {
    std::error_code directory_error;
    std::filesystem::create_directories(path.parent_path(), directory_error);
    if (directory_error) {
        error = i18n::select(L"No se pudo crear la carpeta donde se guardan las revisiones.",
                             L"The review storage folder could not be created.");
        return false;
    }

    const auto temporary = path.wstring() + L".tmp";
    std::ofstream output(std::filesystem::path(temporary), std::ios::binary | std::ios::trunc);
    if (!output) {
        error = i18n::select(L"No se pudo crear el archivo de revisión.", L"The review file could not be created.");
        return false;
    }

    output << "HVS1\n";
    output << "META\t" << encode(snapshot.created_at) << '\t' << encode(snapshot.computer_name)
           << '\t' << encode(snapshot.architecture) << '\n';
    for (const auto& component : snapshot.components) {
        output << "COMPONENT\t" << encode(component.type) << '\t' << encode(component.slot)
               << '\t' << encode(component.manufacturer) << '\t' << encode(component.model)
               << '\t' << encode(component.serial) << '\t' << encode(component.details) << '\n';
    }
    output.flush();
    if (!output) {
        error = i18n::select(L"No se pudo terminar de guardar la revisión.", L"The review could not be fully saved.");
        output.close();
        DeleteFileW(temporary.c_str());
        return false;
    }
    output.close();

    if (!MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        error = i18n::select(L"No se pudo completar el guardado seguro de la revisión.",
                             L"The review could not be saved safely.");
        DeleteFileW(temporary.c_str());
        return false;
    }
    return true;
}

std::filesystem::path dated_review_path(const Snapshot& snapshot) {
    std::wstring filename = snapshot.created_at;
    for (auto& ch : filename) {
        if (ch == L':' || ch == L' ' || ch == L'/') ch = L'-';
    }
    return data_directory() / L"revisiones" / (filename + L".hvs");
}

}  // namespace

std::filesystem::path data_directory() {
    PWSTR raw_path = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, KF_FLAG_CREATE, nullptr, &raw_path))) {
        const std::filesystem::path path = std::filesystem::path(raw_path) / L"HardwareVault";
        CoTaskMemFree(raw_path);
        return path;
    }
    return std::filesystem::current_path() / L"HardwareVaultData";
}

bool save_baseline(const Snapshot& snapshot, std::wstring& error) {
    if (!write_snapshot(data_directory() / L"revision-inicial.hvs", snapshot, error)) return false;
    return write_snapshot(dated_review_path(snapshot), snapshot, error);
}

bool save_review(const Snapshot& snapshot, std::wstring& error) {
    return write_snapshot(dated_review_path(snapshot), snapshot, error);
}

std::optional<Snapshot> load_baseline(std::wstring& error) {
    const auto path = data_directory() / L"revision-inicial.hvs";
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        error = i18n::select(L"Todavía no existe una revisión inicial. Prepara el equipo antes de entregarlo.",
                             L"There is no initial review yet. Prepare the computer before handing it over.");
        return std::nullopt;
    }

    std::string line;
    if (!std::getline(input, line) || line != "HVS1") {
        error = i18n::select(L"La revisión inicial no tiene un formato válido.",
                             L"The initial review has an invalid format.");
        return std::nullopt;
    }

    Snapshot snapshot;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const auto fields = split_tabs(line);
        if (fields.size() == 4 && fields[0] == "META") {
            snapshot.created_at = decode(fields[1]);
            snapshot.computer_name = decode(fields[2]);
            snapshot.architecture = decode(fields[3]);
        } else if (fields.size() == 7 && fields[0] == "COMPONENT") {
            snapshot.components.push_back(Component{
                decode(fields[1]), decode(fields[2]), decode(fields[3]), decode(fields[4]),
                decode(fields[5]), decode(fields[6])});
        }
    }

    if (snapshot.created_at.empty() || snapshot.components.empty()) {
        error = i18n::select(L"La revisión inicial está incompleta o dañada.",
                             L"The initial review is incomplete or damaged.");
        return std::nullopt;
    }
    return snapshot;
}

}  // namespace hv
