#include "control/events.h"

#include "control/paths.h"

#include <chrono>
#include <deque>
#include <fstream>
#include <sstream>

namespace unfreeze::control {

namespace {

// Tabs and newlines would break the one-line, tab-separated format.
std::string flatten(std::string text)
{
    for (char& c : text) {
        if (c == '\t' || c == '\n') {
            c = ' ';
        }
    }
    return text;
}

} // namespace

void log_event(const std::string& kind, const std::string& unit, const std::string& text)
{
    auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
                   std::chrono::system_clock::now().time_since_epoch())
                   .count();
    std::ofstream(events_path(), std::ios::app)
        << now << '\t' << flatten(kind) << '\t' << flatten(unit) << '\t' << flatten(text) << '\n';
}

std::vector<Event> recent_events(std::size_t count)
{
    std::ifstream in(events_path());
    std::deque<Event> events;
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream fields(line);
        Event event;
        std::string time;
        if (!std::getline(fields, time, '\t') || !std::getline(fields, event.kind, '\t') ||
            !std::getline(fields, event.unit, '\t') || !std::getline(fields, event.text)) {
            continue;
        }
        event.time_ms = std::stoll(time);
        events.push_back(std::move(event));
        if (events.size() > count) {
            events.pop_front();
        }
    }
    return {events.begin(), events.end()};
}

} // namespace unfreeze::control
