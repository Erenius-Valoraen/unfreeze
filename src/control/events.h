#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace unfreeze::control {

// One line of the decision log behind `unfreeze why` and the TUI.
struct Event {
    std::int64_t time_ms = 0; // wall clock, milliseconds since the epoch
    std::string kind;         // budget, pause, resume, note, start, user
    std::string unit;
    std::string text;
};

void log_event(const std::string& kind, const std::string& unit, const std::string& text);

// The last `count` events, oldest first.
std::vector<Event> recent_events(std::size_t count);

} // namespace unfreeze::control
