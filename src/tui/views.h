#pragma once

#include "tui/history.h"
#include "tui/snapshot.h"

#include <ftxui/dom/elements.hpp>

#include <map>
#include <string>

namespace unfreeze::tui {

// The graphs need a little memory of the past.
struct Histories {
    History desktop_stall;                       // share of time, 0..1
    History jobs_memory;                         // bytes
    std::map<std::string, History> job_refaults; // per job, pages per second
};

ftxui::Element header(const Snapshot& snapshot);
ftxui::Element explanation(const Snapshot& snapshot);
ftxui::Element memory_panel(const Snapshot& snapshot, const Histories& histories);
ftxui::Element jobs_panel(const Snapshot& snapshot, const Histories& histories, int selected);
ftxui::Element decisions_panel(const Snapshot& snapshot);
ftxui::Element footer();
ftxui::Element help_text();

} // namespace unfreeze::tui
