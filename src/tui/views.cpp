#include "tui/views.h"

#include "common/size.h"
#include "tui/explain.h"

#include <algorithm>
#include <ctime>
#include <format>

using namespace ftxui;

namespace unfreeze::tui {

namespace {

constexpr int map_width = 52;

// One coloured stretch of the memory map, proportional to `bytes`.
Element segment(std::uint64_t bytes, std::uint64_t total, Color colour, const char* fill)
{
    int width =
        static_cast<int>(static_cast<double>(bytes) / static_cast<double>(total) * map_width + 0.5);
    std::string cells;
    for (int i = 0; i < width; ++i) {
        cells += fill;
    }
    return text(cells) | color(colour);
}

Element legend(const char* fill, Color colour, const std::string& label)
{
    return hbox({text(fill) | color(colour), text(" " + label)});
}

Element small_graph(const History& history, double top, Color colour)
{
    // The graph is drawn after this returns, so it keeps its own copy.
    return graph([history, top](int w, int h) { return history.columns(w, h, top); }) |
           color(colour) | size(HEIGHT, EQUAL, 4);
}

Color state_colour(const control::JobView& job)
{
    if (job.thrashing) {
        return Color::Red;
    }
    switch (job.state) {
    case control::JobState::running:
        return Color::Green;
    case control::JobState::paused:
        return Color::Yellow;
    case control::JobState::held:
        return Color::Blue;
    }
    return Color::White;
}

std::string clock_time(std::int64_t ms)
{
    std::time_t t = ms / 1000;
    char out[16];
    std::strftime(out, sizeof out, "%H:%M:%S", std::localtime(&t));
    return out;
}

} // namespace

Element header(const Snapshot& s)
{
    auto daemon = s.daemon ? text(" ● watching ") | color(Color::Green)
                           : text(" ○ not running ") | color(Color::GrayDark);
    return hbox({text(" unfreeze ") | bold | inverted, text("  keeps your desktop responsive "),
                 filler(), daemon});
}

Element explanation(const Snapshot& s)
{
    Elements lines;
    for (const auto& line : explain(s)) {
        lines.push_back(paragraph(line));
    }
    return window(text(" What's happening "), vbox(std::move(lines)));
}

Element memory_panel(const Snapshot& s, const Histories& h)
{
    std::uint64_t total = std::max<std::uint64_t>(s.memory.total, 1);
    std::uint64_t jobs = std::min(s.jobs_memory(), total);
    std::uint64_t free = std::min(s.memory.available, total - jobs);
    std::uint64_t others = total - jobs - free;
    std::uint64_t reserve = std::min(s.reserve, free);

    auto map =
        hbox({segment(others, total, Color::Cyan, "█"), segment(jobs, total, Color::Magenta, "█"),
              segment(free - reserve, total, Color::GrayDark, "░"),
              segment(reserve, total, Color::Green, "▒")});
    std::uint64_t swap_used = s.memory.swap_total - s.memory.swap_free;
    float swap_share = s.memory.swap_total
                           ? static_cast<float>(swap_used) / static_cast<float>(s.memory.swap_total)
                           : 0.f;

    return window(
        text(" Memory "),
        vbox({
            map,
            legend("█", Color::Cyan, "desktop and other apps  " + format_size(others)),
            legend("█", Color::Magenta, "jobs under unfreeze     " + format_size(jobs)),
            legend("░", Color::GrayDark, "free                    " + format_size(free)),
            legend("▒", Color::Green, "kept for the desktop    " + format_size(s.reserve)),
            text(s.budget ? "Budget for all jobs: " + format_size(*s.budget)
                          : "Budget: set when a job starts") |
                dim,
            separator(),
            hbox({text("Swap "), gauge(swap_share) | flex,
                  text(" " + format_size(swap_used) + " / " + format_size(s.memory.swap_total))}),
            separator(),
            text(std::format("Desktop memory stall: {:.0f}%  (last 3 min)", 100 * s.desktop_stall)),
            small_graph(h.desktop_stall, 0.25, Color::Red),
        }));
}

Element jobs_panel(const Snapshot& s, const Histories& h, int selected)
{
    if (s.jobs.empty()) {
        return window(text(" Jobs "),
                      vbox({text("No jobs yet.") | dim, text("Press n to run one.") | dim}) | flex);
    }
    Elements rows;
    for (std::size_t i = 0; i < s.jobs.size(); ++i) {
        const auto& job = s.jobs[i];
        std::string state = job.thrashing ? "thrashing" : control::state_name(job.state);
        auto refaults = h.job_refaults.find(job.unit);
        Element spark = refaults == h.job_refaults.end()
                            ? text("")
                            : graph([r = refaults->second](int w, int ht) {
                                  return r.columns(w, ht, std::max(r.max(), 5000.0));
                              }) | color(Color::Red) |
                                  size(WIDTH, EQUAL, 16) | size(HEIGHT, EQUAL, 1);
        auto row = hbox({
            text(display_name(job.unit)) | size(WIDTH, EQUAL, 24),
            text(state) | color(state_colour(job)) | size(WIDTH, EQUAL, 11),
            text(format_size(job.memory)) | size(WIDTH, EQUAL, 10),
            text(job.swapped ? format_size(job.swapped) + " swapped" : "") | dim |
                size(WIDTH, EQUAL, 16),
            spark,
        });
        rows.push_back(static_cast<int>(i) == selected ? row | inverted : row);
    }
    auto heading =
        hbox({text("job") | size(WIDTH, EQUAL, 24), text("state") | size(WIDTH, EQUAL, 11),
              text("memory") | size(WIDTH, EQUAL, 10), text("") | size(WIDTH, EQUAL, 16),
              text("refaults")}) |
        dim;
    return window(text(" Jobs "), vbox({heading, vbox(std::move(rows))}) | flex);
}

Element decisions_panel(const Snapshot& s)
{
    Elements lines;
    for (auto it = s.events.rbegin(); it != s.events.rend(); ++it) {
        lines.push_back(hbox({text(clock_time(it->time_ms) + "  ") | dim,
                              text(it->kind) | bold | size(WIDTH, EQUAL, 8), paragraph(it->text)}));
    }
    if (lines.empty()) {
        lines.push_back(text("No decisions yet.") | dim);
    }
    return window(text(" Decisions, newest first (unfreeze why) "), vbox(std::move(lines)));
}

Element footer()
{
    auto key = [](const char* k, const char* what) {
        return hbox(
            {text(std::string(" ") + k + " ") | inverted, text(std::string(" ") + what + "  ")});
    };
    return hbox({key("n", "run a job"), key("p", "pause/resume"), key("s", "stop"),
                 key("↑↓", "select"), key("d", "daemon"), key("b", "benchmark"), key("?", "help"),
                 key("q", "quit")});
}

Element help_text()
{
    return vbox({
        paragraph("unfreeze keeps your desktop smooth while heavy jobs run."),
        text(""),
        paragraph("Budget: all jobs together may use what's free minus a reserve kept for the "
                  "desktop. A job that grows past the budget has to reclaim its own memory, so "
                  "your apps don't pay for it."),
        text(""),
        paragraph("Thrashing: a job that needs more memory than it has keeps pulling pages back "
                  "from swap. We spot it from that refault rate. The kernel's own pressure "
                  "signal (PSI) misses most of this."),
        text(""),
        paragraph("Taking turns: when jobs can't all fit, running them together makes all of "
                  "them crawl. unfreeze pauses one, moves its memory to swap, and lets the "
                  "others run at full speed, then swaps them around."),
        text(""),
        paragraph("Held: a job you paused with p. unfreeze never resumes it on its own."),
    });
}

} // namespace unfreeze::tui
