#include "common/vmstat.h"

#include "common/file.h"
#include "common/text.h"

namespace unfreeze {

std::uint64_t read_oom_kills() { return parse_vmstat(read_file("/proc/vmstat"), "oom_kill"); }

std::uint64_t parse_vmstat(std::string_view text, std::string_view name)
{
    // Lines look like "oom_kill 12".
    for (auto line : split_lines(text)) {
        if (line.size() > name.size() && line.starts_with(name) && line[name.size()] == ' ') {
            return parse_leading_uint(line.substr(name.size())).value_or(0);
        }
    }
    return 0;
}

} // namespace unfreeze
