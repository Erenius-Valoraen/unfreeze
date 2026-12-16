#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace unfreeze {

// Parses sizes like "512M", "4G" or "1048576". Suffixes are powers of 1024.
// Throws std::invalid_argument on anything else.
std::uint64_t parse_size(std::string_view text);

// Formats a byte count for people, e.g. "1.5 GiB".
std::string format_size(std::uint64_t bytes);

} // namespace unfreeze
