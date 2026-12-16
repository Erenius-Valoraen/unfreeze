#pragma once

#include <cstdint>
#include <string_view>

namespace unfreeze {

// How many processes the kernel OOM killer has killed since boot, from the
// oom_kill counter in /proc/vmstat. systemd-oomd kills don't count here.
std::uint64_t read_oom_kills();

// Finds one counter in the contents of /proc/vmstat. Returns 0 if missing.
std::uint64_t parse_vmstat(std::string_view text, std::string_view name);

} // namespace unfreeze
