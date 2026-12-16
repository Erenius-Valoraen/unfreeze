#include "tui/explain.h"

#include "common/size.h"

#include <algorithm>

namespace unfreeze::tui {

namespace {

constexpr std::uint64_t low_swap = 1ULL << 30;

} // namespace

std::vector<std::string> explain(const Snapshot& s)
{
    std::vector<std::string> lines;
    if (!s.daemon) {
        lines.push_back("unfreeze isn't running. Press d to start it, or n to run a job, "
                        "which starts it too.");
        return lines;
    }
    if (s.jobs.empty()) {
        lines.push_back("No heavy jobs right now. Your desktop has " +
                        format_size(s.memory.available) +
                        " free. Press n to run a build or any big job under unfreeze.");
        return lines;
    }

    std::size_t running = 0;
    for (const auto& job : s.jobs) {
        running += job.state == control::JobState::running;
    }
    std::string budget = s.budget ? format_size(*s.budget) : "the free memory";
    lines.push_back(std::to_string(running) + " of " + std::to_string(s.jobs.size()) +
                    " jobs running inside a budget of " + budget + ". " + format_size(s.reserve) +
                    " is kept free for the desktop, so the jobs reclaim their own memory "
                    "instead of taking yours.");

    for (const auto& job : s.jobs) {
        std::string name = display_name(job.unit);
        if (job.thrashing) {
            lines.push_back(name + " needs more memory than it has (" +
                            std::to_string(static_cast<long>(job.refaults_per_second)) +
                            " pages/s coming back from swap), so it runs slowly. "
                            "The desktop is protected.");
        } else if (job.state == control::JobState::paused) {
            lines.push_back(name + " is paused, its memory moved to swap, until there's room. "
                                   "Jobs take turns instead of thrashing.");
        } else if (job.state == control::JobState::held) {
            lines.push_back(name + " is paused because you paused it. Press p to resume it.");
        }
    }

    if (s.desktop_stall > 0.05) {
        lines.push_back("The desktop is feeling memory pressure right now; unfreeze is "
                        "squeezing the jobs' budget to give it room.");
    }
    if (s.memory.swap_free < low_swap) {
        lines.push_back("Swap is almost full, so a paused job can't be moved out of memory; "
                        "it's frozen in place instead.");
    }
    return lines;
}

} // namespace unfreeze::tui
