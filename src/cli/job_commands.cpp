#include "cli/commands.h"
#include "common/meminfo.h"
#include "common/size.h"
#include "control/actuator.h"
#include "control/daemon.h"
#include "control/events.h"
#include "control/paths.h"
#include "control/tracker.h"

#include <cstdio>
#include <ctime>

namespace unfreeze::cli {

namespace {

std::string job_argument(Args& args, const char* command)
{
    if (args.done()) {
        throw UsageError(std::string(command) + " needs a job, e.g. unfreeze " + command +
                         " ninja");
    }
    std::string name = args.next();
    auto unit = control::find_job(name);
    if (!unit) {
        throw std::runtime_error("no job matches '" + name + "' (see unfreeze status)");
    }
    return *unit;
}

std::string clock_time(std::int64_t ms)
{
    std::time_t t = ms / 1000;
    char text[16];
    std::strftime(text, sizeof text, "%H:%M:%S", std::localtime(&t));
    return text;
}

} // namespace

int status_command(Args&)
{
    Cgroup slice = control::jobs_slice_cgroup();
    MemInfo memory = read_meminfo();
    auto budget = slice.memory_high();

    std::printf("Daemon:  %s\n", control::daemon_running() ? "running" : "not running");
    std::printf("Memory:  %s available of %s, swap %s free\n",
                format_size(memory.available).c_str(), format_size(memory.total).c_str(),
                format_size(memory.swap_free).c_str());
    std::printf("Budget:  %s for all jobs together\n\n",
                budget ? format_size(*budget).c_str() : "none yet");

    // Two samples a second apart, to get rates.
    control::Tracker tracker(slice);
    tracker.update(now());
    sleep_until(now() + seconds(1));
    tracker.update(now());

    if (tracker.jobs().empty()) {
        std::puts("No jobs. Start one with: unfreeze run <command>");
        return 0;
    }
    std::printf("%-44s %-8s %10s %10s %12s\n", "JOB", "STATE", "MEMORY", "IN SWAP", "REFAULTS/S");
    for (const auto& job : tracker.jobs()) {
        std::printf("%-44s %-8s %10s %10s %12.0f%s\n", job.unit.c_str(),
                    control::state_name(job.state), format_size(job.memory).c_str(),
                    format_size(job.swapped).c_str(), job.refaults_per_second,
                    job.thrashing ? "  thrashing" : "");
    }
    return 0;
}

int why_command(Args& args)
{
    std::size_t count = args.done() ? 20 : static_cast<std::size_t>(args.number("why"));
    auto events = control::recent_events(count);
    if (events.empty()) {
        std::puts("Nothing has happened yet.");
    }
    for (const auto& event : events) {
        std::printf("%s  %-7s %s\n", clock_time(event.time_ms).c_str(), event.kind.c_str(),
                    event.text.c_str());
    }
    return 0;
}

int pause_command(Args& args)
{
    std::string unit = job_argument(args, "pause");
    auto cgroup = Cgroup::of_unit(unit);
    control::set_held(unit, true);
    control::pause_job(unit, *cgroup, read_meminfo().swap_free);
    control::log_event("user", unit,
                       "you paused " + unit + "; it stays paused until you resume it");
    std::printf("Paused %s\n", unit.c_str());
    return 0;
}

int resume_command(Args& args)
{
    std::string unit = job_argument(args, "resume");
    control::set_held(unit, false);
    control::resume_job(unit);
    control::log_event("user", unit, "you resumed " + unit);
    std::printf("Resumed %s\n", unit.c_str());
    return 0;
}

int stop_command(Args& args)
{
    std::string unit = job_argument(args, "stop");
    control::set_held(unit, false);
    control::resume_job(unit); // a frozen job can't handle the stop signal
    control::stop_job(unit);
    control::log_event("user", unit, "you stopped " + unit);
    std::printf("Stopped %s\n", unit.c_str());
    return 0;
}

} // namespace unfreeze::cli
