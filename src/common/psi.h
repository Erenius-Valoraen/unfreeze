#pragma once

#include "common/clock.h"

#include <string_view>

namespace unfreeze {

// Total time tasks have been stalled on one resource since boot, from the
// kernel's pressure stall information (PSI).
//
// "some" counts time when at least one task was waiting for the resource.
// "full" counts time when every runnable task was waiting at once, so
// nothing useful happened at all.
struct Stall {
    Nanos some = 0;
    Nanos full = 0;
};

struct Pressure {
    Stall cpu;
    Stall memory;
    Stall io;
};

// System-wide totals from /proc/pressure/{cpu,memory,io}.
Pressure read_pressure();

// Parses the contents of one pressure file.
Stall parse_stall(std::string_view text);

Pressure operator-(const Pressure& end, const Pressure& start);

} // namespace unfreeze
