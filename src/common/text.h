#pragma once

#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

namespace unfreeze {

std::vector<std::string_view> split_lines(std::string_view text);

// Parses a whole string as an unsigned number. "12" works, "12x" doesn't.
std::optional<std::uint64_t> parse_uint(std::string_view text);

// Skips leading spaces and parses the number that follows, ignoring anything
// after it. Handy for "MemTotal:    16043044 kB".
std::optional<std::uint64_t> parse_leading_uint(std::string_view text);

} // namespace unfreeze
