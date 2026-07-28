#pragma once

#include <string>
#include <vector>

namespace hv {

struct Component {
    std::wstring type;
    std::wstring slot;
    std::wstring manufacturer;
    std::wstring model;
    std::wstring serial;
    std::wstring details;
};

struct Snapshot {
    std::wstring created_at;
    std::wstring computer_name;
    std::wstring architecture;
    std::vector<Component> components;
};

}  // namespace hv

