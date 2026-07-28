#pragma once

#include "core/snapshot.h"

#include <string>
#include <vector>

namespace hv {

enum class ComparisonStatus {
    unchanged,
    review,
    changed,
};

struct ComparisonResult {
    ComparisonStatus status{ComparisonStatus::unchanged};
    std::vector<std::wstring> messages;
};

ComparisonResult compare_snapshots(const Snapshot& before, const Snapshot& after);
std::wstring component_display_name(const Component& component);
std::wstring component_confidence(const Component& component);

}  // namespace hv
