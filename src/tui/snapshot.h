#pragma once

#include "common/meminfo.h"
#include "control/events.h"
#include "control/model.h"

#include <optional>
#include <string>
#include <vector>

namespace unfreeze::tui {

using control::display_name;

// Everything the dashboard shows, read once a second.
struct Snapshot {
    bool daemon = false;
    MemInfo memory;
    std::optional<std::uint64_t> budget; // memory.high on the jobs' slice
    std::uint64_t reserve = 0;           // what the budget keeps back for the desktop
    double desktop_stall = 0;            // system-wide memory stall share, last second
    std::vector<control::JobView> jobs;
    std::vector<control::Event> events;

    std::uint64_t jobs_memory() const
    {
        std::uint64_t total = 0;
        for (const auto& job : jobs) {
            total += job.memory;
        }
        return total;
    }
};

} // namespace unfreeze::tui
