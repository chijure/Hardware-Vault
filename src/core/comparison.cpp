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
    return normalized(component.manufacturer + L"|" + component.model + L"|" + component.details);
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
            result.messages.push_back(L"Parece diferente: " + component_display_name(*old_component));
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

