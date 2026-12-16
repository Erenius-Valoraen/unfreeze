#include "common/size.h"

#include <array>
#include <charconv>
#include <format>
#include <stdexcept>

namespace unfreeze {

namespace {

constexpr std::uint64_t kib = 1024;

std::uint64_t multiplier_for(std::string_view suffix)
{
    if (suffix.empty()) {
        return 1;
    }
    if (suffix == "K") {
        return kib;
    }
    if (suffix == "M") {
        return kib * kib;
    }
    if (suffix == "G") {
        return kib * kib * kib;
    }
    return 0;
}

} // namespace

std::uint64_t parse_size(std::string_view text)
{
    std::uint64_t number = 0;
    auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), number);
    auto multiplier = multiplier_for(std::string_view(end, text.data() + text.size()));

    if (error != std::errc{} || multiplier == 0) {
        throw std::invalid_argument(
            std::format("invalid size '{}', expected something like 512M or 4G", text));
    }
    return number * multiplier;
}

std::string format_size(std::uint64_t bytes)
{
    constexpr std::array units{"B", "KiB", "MiB", "GiB", "TiB"};
    auto value = static_cast<double>(bytes);
    std::size_t unit = 0;
    while (value >= 1024 && unit + 1 < units.size()) {
        value /= 1024;
        ++unit;
    }
    return unit == 0 ? std::format("{} B", bytes) : std::format("{:.1f} {}", value, units[unit]);
}

} // namespace unfreeze
