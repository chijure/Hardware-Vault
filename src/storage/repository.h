#pragma once

#include "core/snapshot.h"

#include <filesystem>
#include <optional>
#include <string>

namespace hv {

std::filesystem::path data_directory();
bool save_baseline(const Snapshot& snapshot, std::wstring& error);
bool save_review(const Snapshot& snapshot, std::wstring& error);
std::optional<Snapshot> load_baseline(std::wstring& error);

}  // namespace hv

