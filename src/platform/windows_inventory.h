#pragma once

#include "core/snapshot.h"

#include <string>

namespace hv {

struct CollectionResult {
    bool success{false};
    Snapshot snapshot;
    std::wstring error;
};

CollectionResult collect_windows_inventory();

}  // namespace hv
