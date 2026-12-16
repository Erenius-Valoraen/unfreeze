#include "bench/run.h"

#include "bench/report.h"
#include "bench/samples.h"
#include "bench/workset.h"
#include "common/meminfo.h"
#include "common/process.h"
#include "common/psi.h"
#include "common/signals.h"
#include "common/size.h"
#include "common/vmstat.h"

#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>

namespace unfreeze::bench {

namespace {

constexpr std::size_t workset_bytes = 64 << 20;
constexpr Nanos frame_period = milliseconds(16);

volatile std::sig_atomic_t interrupted = 0;

void on_interrupt(int) { interrupted = 1; }

std::string env_or(const char* name, const std::string& fallback)
{
    const char* value = std::getenv(name);
    return value ? value : fallback;
}

std::string cache_dir()
{
    return env_or("XDG_CACHE_HOME", env_or("HOME", "/tmp") + "/.cache") + "/unfreeze";
}

// A moment in the run, with the kernel's counters at that moment. What
// happened during a phase is the difference between the marks at its ends.
struct Mark {
    Nanos time = 0;
    Pressure pressure;
    std::uint64_t oom_kills = 0;
};

Mark mark() { return {now(), read_pressure(), read_oom_kills()}; }

PhaseStats phase(std::string name, std::span<const Frame> frames, const Mark& start,
                 const Mark& end)
{
    auto stats = summarize(std::move(name), frames, start.time, end.time, frame_period);
    stats.stalls = end.pressure - start.pressure;
    stats.oom_kills = end.oom_kills - start.oom_kills;
    return stats;
}

// The hog's last reported work count, or 0 if it never reported.
std::uint64_t read_work(const std::string& path)
{
    std::ifstream in(path);
    std::uint64_t work = 0;
    in >> work;
    return work;
}

std::string describe_load(const BenchOptions& options)
{
    if (options.command.empty()) {
        return std::string("memory hog (") + pattern_name(options.pattern) + "), " +
               format_size(options.hog_bytes);
    }
    std::string text;
    for (const auto& word : options.command) {
        text += (text.empty() ? "" : " ") + word;
    }
    return text;
}

bool countdown()
{
    std::puts("This test fills memory on purpose. Your desktop may stop responding until the\n"
              "load ends or hits its time limit. Save your work first.");
    for (int left = 5; left > 0; --left) {
        std::printf("\rStarting in %d s, press Ctrl-C to cancel. ", left);
        std::fflush(stdout);
        if (!sleep_until(now() + seconds(1), &interrupted)) {
            std::puts("\nCancelled.");
            return false;
        }
    }
    std::puts("");
    return true;
}

// What's free right now, minus 5% of RAM as headroom for everything else.
std::uint64_t containment_limit()
{
    MemInfo memory = read_meminfo();
    std::uint64_t headroom = memory.total / 20;
    return memory.available > headroom ? memory.available - headroom : memory.available;
}

// Runs the load in its own scope until it exits, hits the time limit or the
// user presses Ctrl-C. Returns how it ended.
std::string run_load(const BenchOptions& options, const std::string& self, const std::string& unit,
                     const std::string& progress)
{
    auto command = options.command;
    if (command.empty()) {
        command = {self,         "hog",
                   "--size",     std::to_string(options.hog_bytes),
                   "--pattern",  pattern_name(options.pattern),
                   "--grow",     std::to_string(options.grow_time / seconds(1)),
                   "--progress", progress};
    }

    std::vector<std::string> properties;
    if (options.contain) {
        std::uint64_t limit = containment_limit();
        std::printf("Containing the load to %s\n", format_size(limit).c_str());
        properties.push_back("MemoryHigh=" + std::to_string(limit));
    }

    std::uint64_t oom_kills_before = read_oom_kills();
    pid_t pid = spawn_in_scope(unit, options.load_slice, command, properties);
    if (auto status = wait_until(pid, now() + options.limit, &interrupted)) {
        // Both the kernel OOM killer and systemd-oomd kill with SIGKILL. Only
        // the kernel's kills show up in /proc/vmstat, which tells them apart.
        if (status->signaled && status->code == SIGKILL) {
            return read_oom_kills() > oom_kills_before
                       ? "killed by the kernel OOM killer"
                       : "killed by SIGKILL, not the kernel (likely systemd-oomd)";
        }
        return describe(*status);
    }
    stop_scope(unit);
    wait_for(pid);
    // The OOM killer can strike just as the time limit hits.
    if (read_oom_kills() > oom_kills_before) {
        return "killed by the kernel OOM killer";
    }
    return interrupted ? "stopped by Ctrl-C" : "stopped at the time limit";
}

} // namespace

int run_bench(const BenchOptions& options)
{
    handle_signals({SIGINT, SIGTERM}, on_interrupt);

    std::string self = std::filesystem::read_symlink("/proc/self/exe");
    std::string id = std::to_string(getpid());
    std::string workset = cache_dir() + "/probe-workset";
    std::string run_dir = env_or("XDG_RUNTIME_DIR", "/tmp") + "/unfreeze-bench-" + id;
    std::string samples = run_dir + ".csv";
    std::string progress = run_dir + "-progress";

    std::printf("Load: %s, for at most %.0f s\n", describe_load(options).c_str(),
                to_seconds(options.limit));
    if (!options.skip_countdown && !countdown()) {
        return 130;
    }

    create_workset(workset, workset_bytes);
    pid_t probe = spawn_in_scope("unfreeze-bench-probe-" + id, options.probe_slice,
                                 {self, "probe", "--workset", workset, "--out", samples});
    sleep_until(now() + seconds(1), &interrupted); // let the probe load its working set

    std::puts("Measuring baseline...");
    Mark baseline_start = mark();
    sleep_until(baseline_start.time + options.baseline, &interrupted);

    Mark load_start = mark();
    std::string outcome = "not started";
    if (!interrupted) {
        std::puts("Running load...");
        outcome = run_load(options, self, "unfreeze-bench-load-" + id, progress);
    }
    Mark load_end = mark();

    std::puts("Measuring recovery...");
    sleep_until(load_end.time + options.recovery, &interrupted);
    Mark recovery_end = mark();

    kill(probe, SIGTERM);
    wait_for(probe);
    auto frames = read_frames(samples);
    std::filesystem::remove(samples);
    std::uint64_t work = read_work(progress);
    std::filesystem::remove(progress);

    BenchResult result{
        .machine = describe_machine(),
        .load = describe_load(options),
        .load_outcome = outcome,
        .load_work = work,
        .phases = {phase("baseline", frames, baseline_start, load_start),
                   phase("load", frames, load_start, load_end),
                   phase("recovery", frames, load_end, recovery_end)},
    };
    print_report(result);
    if (!options.json_path.empty()) {
        write_json(options.json_path, result);
        std::printf("\nWrote %s\n", options.json_path.c_str());
    }
    return 0;
}

} // namespace unfreeze::bench
