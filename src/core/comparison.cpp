#include "core/comparison.h"

#include <algorithm>
#include <cwctype>
#include <map>

namespace hv {
namespace {

std::wstring normalized(std::wstring value) {
    value.erase(std::remove_if(value.begin(), value.end(), [](wchar_t ch) {
        return ch == L'\r' || ch == L'\n';
    }), value.end());
    std::transform(value.begin(), value.end(), value.begin(), [](wchar_t ch) {
        return static_cast<wchar_t>(std::towupper(ch));
    });
    return value;
}

std::wstring identity(const Component& component) {
    if (!component.serial.empty()) {
        return normalized(component.serial);
    }
    // Volatile details such as battery charge and driver version must never be
    // treated as identity. Without a serial number we can only compare the
    // manufacturer and model, and report a lower confidence to the user.
    return normalized(component.manufacturer + L"|" + component.model);
}

std::wstring key(const Component& component) {
    return normalized(component.type + L"|" + component.slot);
}

}  // namespace

std::wstring component_display_name(const Component& component) {
    if (!component.model.empty()) {
        return component.type + L" (" + component.model + L")";
    }
    return component.type;
}

std::wstring component_confidence(const Component& component) {
    if (!component.serial.empty()) {
        return L"Alta — Windows proporcionó un identificador único";
    }
    if (!component.manufacturer.empty() && !component.model.empty()) {
        return L"Media — se comparan fabricante y modelo";
    }
    return L"Baja — Windows no proporcionó suficientes identificadores";
}

ComparisonResult compare_snapshots(const Snapshot& before, const Snapshot& after) {
    ComparisonResult result;
    std::map<std::wstring, const Component*> previous;
    std::map<std::wstring, const Component*> current;

    for (const auto& component : before.components) {
        previous[key(component)] = &component;
    }
    for (const auto& component : after.components) {
        current[key(component)] = &component;
    }

    for (const auto& [component_key, old_component] : previous) {
        const auto found = current.find(component_key);
        if (found == current.end()) {
            result.status = ComparisonStatus::changed;
            result.messages.push_back(L"Ya no se encontro: " + component_display_name(*old_component));
            continue;
        }

        const Component& new_component = *found->second;
        if (identity(*old_component) != identity(new_component)) {
            result.status = ComparisonStatus::changed;
            std::wstring message = L"Parece diferente: " + component_display_name(*old_component);
            if (!old_component->serial.empty() && !new_component.serial.empty()) {
                message += L" (el identificador único no coincide)";
            } else {
                message += L" (cambió el fabricante o modelo disponible)";
            }
            result.messages.push_back(std::move(message));
        }
    }

    for (const auto& [component_key, new_component] : current) {
        if (!previous.contains(component_key)) {
            if (result.status == ComparisonStatus::unchanged) {
                result.status = ComparisonStatus::review;
            }
            result.messages.push_back(L"Componente nuevo detectado: " + component_display_name(*new_component));
        }
    }

    if (result.messages.empty()) {
        result.messages.push_back(L"No se detectaron cambios importantes en los componentes disponibles.");
    }

    return result;
}

}  // namespace hv
