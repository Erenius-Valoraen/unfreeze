#include "common/meminfo.h"

#include "common/file.h"
#include "common/text.h"

namespace unfreeze {

namespace {

// Lines look like "MemTotal:       16043044 kB".
void read_field(std::string_view line, std::string_view key, std::uint64_t& out)
{
    if (!line.starts_with(key)) {
        return;
    }
    line.remove_prefix(key.size());
    if (auto kib = parse_leading_uint(line)) {
        out = *kib * 1024;
    }
}

} // namespace

MemInfo read_meminfo() { return parse_meminfo(read_file("/proc/meminfo")); }

MemInfo parse_meminfo(std::string_view text)
{
    MemInfo info;
    for (auto line : split_lines(text)) {
        read_field(line, "MemTotal:", info.total);
        read_field(line, "MemAvailable:", info.available);
        read_field(line, "SwapTotal:", info.swap_total);
        read_field(line, "SwapFree:", info.swap_free);
    }
    return info;
}

} // namespace unfreeze
