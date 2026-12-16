#pragma once

#include <string>

namespace unfreeze {

// Reads a whole file, such as /proc/meminfo, into a string.
std::string read_file(const std::string& path);

} // namespace unfreeze
