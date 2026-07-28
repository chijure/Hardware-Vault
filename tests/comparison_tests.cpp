#include "core/comparison.h"
#include "i18n/i18n.h"

#include <iostream>

namespace {

hv::Component ram(const wchar_t* serial) {
    return {L"Memoria RAM", L"BANK 0", L"Fabricante", L"Modelo", serial, L"Capacidad: 8 GB"};
}

bool expect(bool condition, const char* message) {
    if (!condition) std::cerr << "Fallo: " << message << '\n';
    return condition;
}

}  // namespace

int main() {
    int failures = 0;

    hv::Snapshot before;
    before.components.push_back(ram(L"ABC123"));

    hv::Snapshot identical = before;
    const auto unchanged = hv::compare_snapshots(before, identical);
    if (!expect(unchanged.status == hv::ComparisonStatus::unchanged,
                "componentes iguales deben permanecer sin cambios")) ++failures;

    hv::Snapshot replaced;
    replaced.components.push_back(ram(L"XYZ999"));
    const auto changed = hv::compare_snapshots(before, replaced);
    if (!expect(changed.status == hv::ComparisonStatus::changed,
                "un numero de serie diferente debe marcar un cambio")) ++failures;

    hv::Snapshot removed;
    const auto missing = hv::compare_snapshots(before, removed);
    if (!expect(missing.status == hv::ComparisonStatus::changed,
                "un componente ausente debe marcar un cambio")) ++failures;

    hv::Snapshot added = before;
    added.components.push_back({L"Almacenamiento", L"DISK 0", L"", L"SSD", L"D123", L"1 TB"});
    const auto new_component = hv::compare_snapshots(before, added);
    if (!expect(new_component.status == hv::ComparisonStatus::review,
                "un componente nuevo debe solicitar revision")) ++failures;

    hv::Snapshot battery_before;
    battery_before.components.push_back({L"Batería", L"BAT0", L"Microsoft", L"Batería compatible", L"",
                                         L"Carga estimada (%): 90"});
    hv::Snapshot battery_after = battery_before;
    battery_after.components.front().details = L"Carga estimada (%): 35";
    const auto battery_charge_changed = hv::compare_snapshots(battery_before, battery_after);
    if (!expect(battery_charge_changed.status == hv::ComparisonStatus::unchanged,
                "un dato variable de bateria no debe parecer un reemplazo")) ++failures;

    if (!expect(hv::component_confidence(before.components.front()).starts_with(L"Alta"),
                "un numero de serie debe producir confianza alta")) ++failures;
    if (!expect(hv::component_confidence(battery_before.components.front()).starts_with(L"Media"),
                "fabricante y modelo sin serie deben producir confianza media")) ++failures;

    hv::i18n::set_language(hv::i18n::Language::english);
    if (!expect(hv::component_confidence(before.components.front()).starts_with(L"High"),
                "la confianza debe estar disponible en ingles")) ++failures;
    const auto english_result = hv::compare_snapshots(before, replaced);
    if (!expect(!english_result.messages.empty() && english_result.messages.front().starts_with(L"Appears different"),
                "los resultados de comparacion deben traducirse al ingles")) ++failures;

    return failures == 0 ? 0 : 1;
}
