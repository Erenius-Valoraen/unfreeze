#include "tui/actions.h"

#include "common/cgroup.h"
#include "common/meminfo.h"
#include "common/process.h"
#include "control/actuator.h"
#include "control/daemon.h"
#include "control/events.h"
#include "control/paths.h"

#include <filesystem>
#include <unistd.h>

namespace unfreeze::tui {

namespace {

std::string self() { return std::filesystem::read_symlink("/proc/self/exe"); }

std::string job_name(const std::string& command)
{
    std::string first = command.substr(0, command.find(' '));
    std::string name;
    for (char c : std::filesystem::path(first).filename().string()) {
        if (std::isalnum(static_cast<unsigned char>(c)) || c == '_') {
            name += c;
        }
    }
    return name.empty() ? "job" : name.substr(0, 20);
}

} // namespace

void start_daemon_if_needed()
{
    if (!control::daemon_running()) {
        control::start_daemon(self());
    }
}

void toggle_daemon(bool running)
{
    if (running) {
        wait_for(spawn({"systemctl", "--user", "stop", control::daemon_unit}));
    } else {
        control::start_daemon(self());
    }
}

std::string start_job(const std::string& command)
{
    start_daemon_if_needed();
    static int counter = 0;
    std::string unit = "unfreeze-job-" + job_name(command) + "-" + std::to_string(getpid()) + "-" +
                       std::to_string(++counter) + ".service";
    std::string log = control::runtime_dir() + "/" + unit + ".log";

    // A transient service, so the job outlives the dashboard and keeps its
    // output out of the way.
    wait_for(spawn({"systemd-run", "--user", "--quiet", "--collect", "--unit", unit,
                    std::string("--slice=") + control::jobs_slice,
                    "--working-directory=" + std::filesystem::current_path().string(),
                    "--property=StandardOutput=file:" + log, "--property=StandardError=file:" + log,
                    "--", "/bin/sh", "-c", command}));
    control::log_event("start", unit, "started from the dashboard: " + command);
    return unit;
}

void toggle_pause(const control::JobView& job)
{
    if (job.state == control::JobState::running) {
        if (auto cgroup = Cgroup::of_unit(job.unit)) {
            control::set_held(job.unit, true);
            control::pause_job(job.unit, *cgroup, read_meminfo().swap_free);
            control::log_event("user", job.unit,
                               "you paused it; it stays paused until you resume it");
        }
    } else {
        control::set_held(job.unit, false);
        control::resume_job(job.unit);
        control::log_event("user", job.unit, "you resumed it");
    }
}

void stop(const control::JobView& job)
{
    control::set_held(job.unit, false);
    control::resume_job(job.unit); // a frozen job can't receive the stop signal
    control::stop_job(job.unit);
    control::log_event("user", job.unit, "you stopped it");
}

std::string benchmark_log() { return control::runtime_dir() + "/benchmark.log"; }

void start_benchmark()
{
    std::filesystem::remove(benchmark_log());
    wait_for(
        spawn({"systemd-run", "--user", "--quiet", "--collect", "--unit",
               "unfreeze-benchmark.service", "--property=StandardOutput=file:" + benchmark_log(),
               "--property=StandardError=file:" + benchmark_log(), "--", self(), "bench", "--yes",
               "--limit", "30"}));
    control::log_event("user", "", "benchmark started; results in " + benchmark_log());
}

} // namespace unfreeze::tui
