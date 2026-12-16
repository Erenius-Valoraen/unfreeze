#include "tui/app.h"

#include "common/psi.h"
#include "control/budget.h"
#include "control/daemon.h"
#include "control/tracker.h"
#include "tui/actions.h"
#include "tui/views.h"

#include <ftxui/component/app.hpp>
#include <ftxui/component/component.hpp>

#include <atomic>
#include <fstream>
#include <mutex>
#include <sstream>
#include <thread>

using namespace ftxui;

namespace unfreeze::tui {

namespace {

// Reads the machine and the jobs once a second on its own thread, so the
// interface never waits on the kernel.
class Sampler {
public:
    Sampler() : tracker_(control::jobs_slice_cgroup())
    {
        last_stall_ = read_pressure().memory.some;
    }

    void sample()
    {
        Nanos when = now();
        tracker_.update(when);
        Snapshot next;
        next.daemon = control::daemon_running();
        next.memory = read_meminfo();
        next.budget = control::jobs_slice_cgroup().memory_high();
        next.jobs = tracker_.jobs();
        next.events = control::recent_events(8);

        Nanos stall = read_pressure().memory.some;
        double elapsed = static_cast<double>(std::max<Nanos>(when - last_time_, 1));
        next.desktop_stall = last_time_ ? static_cast<double>(stall - last_stall_) / elapsed : 0;
        last_stall_ = stall;
        last_time_ = when;

        control::SystemView system{.total = next.memory.total, .available = next.memory.available};
        next.reserve = control::compute_budget(system, next.jobs_memory()).reserve;

        std::lock_guard lock(mutex);
        snapshot = next;
        histories.desktop_stall.push(next.desktop_stall);
        histories.jobs_memory.push(static_cast<double>(next.jobs_memory()));
        for (const auto& job : next.jobs) {
            histories.job_refaults[job.unit].push(job.refaults_per_second);
        }
    }

    std::mutex mutex;
    Snapshot snapshot;
    Histories histories;

private:
    control::Tracker tracker_;
    Nanos last_stall_ = 0;
    Nanos last_time_ = 0;
};

std::string tail(const std::string& path, std::size_t lines)
{
    std::ifstream in(path);
    std::vector<std::string> all;
    std::string line;
    while (std::getline(in, line)) {
        all.push_back(line);
    }
    std::ostringstream out;
    for (std::size_t i = all.size() > lines ? all.size() - lines : 0; i < all.size(); ++i) {
        out << all[i] << '\n';
    }
    return out.str();
}

Element dialog(const std::string& title, Element body)
{
    return window(text(" " + title + " "), body) | size(WIDTH, LESS_THAN, 90) | clear_under |
           center;
}

} // namespace

int run_dashboard()
{
    auto screen = App::Fullscreen();
    Sampler sampler;
    sampler.sample();

    std::atomic<bool> running = true;
    std::thread refresher([&] {
        while (running) {
            sleep_until(now() + seconds(1));
            sampler.sample();
            screen.PostEvent(Event::Custom);
        }
    });

    int selected = 0;
    bool show_new = false, show_help = false, show_bench = false;
    std::string command;

    auto launch = [&] {
        if (!command.empty()) {
            start_job(command);
        }
        command.clear();
        show_new = false;
    };
    InputOption one_line;
    one_line.multiline = false;
    one_line.on_enter = launch; // Enter runs it, no need to tab to the button
    auto input = Input(&command, "e.g. make -j16 in the current directory", one_line);
    auto run_button = Button("Run", launch);
    auto cancel_button = Button("Cancel", [&] { show_new = false; });
    auto new_job = Renderer(
        Container::Vertical({input, Container::Horizontal({run_button, cancel_button})}), [&] {
            return dialog("Run a job under unfreeze",
                          vbox({paragraph("It runs in the background with a memory budget, so your "
                                          "desktop keeps a reserve. Output goes to a log file."),
                                separator(), input->Render() | border,
                                hbox({run_button->Render(), cancel_button->Render()})}));
        });

    auto start_bench = Button("Start", [&] { start_benchmark(); });
    auto close_bench = Button("Close", [&] { show_bench = false; });
    auto bench = Renderer(Container::Horizontal({start_bench, close_bench}), [&] {
        return dialog("Benchmark",
                      vbox({paragraph("Measures how smooth the desktop stays while a memory hog "
                                      "runs for up to 30 s. It fills memory on purpose, so the "
                                      "desktop may stutter. Save your work first."),
                            separator(), text(tail(benchmark_log(), 18)) | dim, separator(),
                            hbox({start_bench->Render(), close_bench->Render()})}));
    });

    auto help =
        Renderer([&] { return dialog("How unfreeze works  (any key to close)", help_text()); });
    help = CatchEvent(help, [&](Event e) {
        if (e != Event::Custom) {
            show_help = false;
        }
        return true;
    });

    auto dashboard = Renderer([&] {
        std::lock_guard lock(sampler.mutex);
        const auto& s = sampler.snapshot;
        selected = std::clamp(selected, 0, std::max(0, static_cast<int>(s.jobs.size()) - 1));
        return vbox({header(s), explanation(s),
                     hbox({memory_panel(s, sampler.histories) | size(WIDTH, EQUAL, 56),
                           jobs_panel(s, sampler.histories, selected) | flex}),
                     decisions_panel(s) | flex, footer()});
    });

    auto with_selected = [&](auto action) {
        control::JobView job;
        {
            std::lock_guard lock(sampler.mutex);
            if (selected >= static_cast<int>(sampler.snapshot.jobs.size())) {
                return;
            }
            job = sampler.snapshot.jobs[static_cast<std::size_t>(selected)];
        }
        action(job);
    };

    auto dialogs =
        Modal(Modal(Modal(dashboard, new_job, &show_new), bench, &show_bench), help, &show_help);

    // The dashboard itself can't take focus, so Modal wouldn't pass it any
    // keys. Handle the global keys out here instead, unless a dialog is open.
    auto component = CatchEvent(dialogs, [&](Event e) {
        if (show_new || show_bench || show_help) {
            if (e == Event::Escape) {
                show_new = show_bench = show_help = false;
                return true;
            }
            return false;
        }
        if (e == Event::Character('q') || e == Event::Escape) {
            screen.Exit();
        } else if (e == Event::ArrowDown || e == Event::Character('j')) {
            ++selected;
        } else if (e == Event::ArrowUp || e == Event::Character('k')) {
            selected = std::max(0, selected - 1);
        } else if (e == Event::Character('n')) {
            show_new = true;
        } else if (e == Event::Character('p')) {
            with_selected([](const control::JobView& job) { toggle_pause(job); });
        } else if (e == Event::Character('s')) {
            with_selected([](const control::JobView& job) { stop(job); });
        } else if (e == Event::Character('d')) {
            toggle_daemon(control::daemon_running());
        } else if (e == Event::Character('b')) {
            show_bench = true;
        } else if (e == Event::Character('?')) {
            show_help = true;
        } else {
            return false;
        }
        return true;
    });

    screen.Loop(component);

    running = false;
    refresher.join();
    return 0;
}

} // namespace unfreeze::tui
