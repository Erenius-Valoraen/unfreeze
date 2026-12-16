#include "common/psi.h"

#include "common/file.h"
#include "common/text.h"

namespace unfreeze {

namespace {

// Lines look like "some avg10=0.00 avg60=1.01 avg300=31.55 total=1069268240".
// The averages are percentages; total is in microseconds.
std::optional<Nanos> total_of(std::string_view line)
{
    auto pos = line.find("total=");
    if (pos == std::string_view::npos) {
        return std::nullopt;
    }
    auto micros = parse_leading_uint(line.substr(pos + 6));
    if (!micros) {
        return std::nullopt;
    }
    return static_cast<Nanos>(*micros) * 1000;
}

Stall read_stall(const char* path) { return parse_stall(read_file(path)); }

Stall operator-(const Stall& end, const Stall& start)
{
    return {end.some - start.some, end.full - start.full};
}

} // namespace

Stall parse_stall(std::string_view text)
{
    Stall stall;
    for (auto line : split_lines(text)) {
        auto total = total_of(line);
        if (!total) {
            continue;
        }
        if (line.starts_with("some")) {
            stall.some = *total;
        } else if (line.starts_with("full")) {
            stall.full = *total;
        }
    }
    return stall;
}

Pressure read_pressure()
{
    return {
        .cpu = read_stall("/proc/pressure/cpu"),
        .memory = read_stall("/proc/pressure/memory"),
        .io = read_stall("/proc/pressure/io"),
    };
}

Pressure operator-(const Pressure& end, const Pressure& start)
{
    return {end.cpu - start.cpu, end.memory - start.memory, end.io - start.io};
}

} // namespace unfreeze
