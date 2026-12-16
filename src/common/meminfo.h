#pragma once

#include <cstdint>
#include <string_view>

namespace unfreeze {

// A few numbers from /proc/meminfo, in bytes.
struct MemInfo {
    std::uint64_t total = 0;
    // What the kernel thinks it could hand out without swapping: free memory
    // plus caches it can drop. A better "free memory" than MemFree.
    std::uint64_t available = 0;
    std::uint64_t swap_total = 0;
    std::uint64_t swap_free = 0;
};

MemInfo read_meminfo();
MemInfo parse_meminfo(std::string_view text);

} // namespace unfreeze
