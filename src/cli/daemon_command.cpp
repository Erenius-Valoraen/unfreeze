#include "cli/commands.h"
#include "common/error.h"
#include "common/signals.h"
#include "common/size.h"
#include "common/unique_fd.h"
#include "control/controller.h"
#include "control/daemon.h"
#include "control/events.h"
#include "control/paths.h"

#include <fcntl.h>
#include <sys/file.h>
#include <sys/mman.h>

#include <cstdio>

namespace unfreeze::cli {

namespace {

volatile std::sig_atomic_t stop_requested = 0;

void request_stop(int) { stop_requested = 1; }

} // namespace

int daemon_command(Args& args)
{
    std::optional<std::uint64_t> max_budget;
    while (!args.done()) {
        std::string flag = args.next();
        if (flag == "--max-budget") {
            max_budget = parse_size(args.value(flag));
        } else {
            throw UsageError("unknown option for daemon: " + flag);
        }
    }

    UniqueFd lock(open(control::daemon_lock_path().c_str(), O_RDONLY | O_CREAT | O_CLOEXEC, 0600));
    if (!lock.valid() || flock(lock.get(), LOCK_EX | LOCK_NB) < 0) {
        throw std::runtime_error("another unfreeze daemon is already running");
    }

    // Under memory pressure the daemon must not be swapped out itself: it is
    // the one thing that has to keep working.
    if (mlockall(MCL_CURRENT | MCL_FUTURE) < 0) {
        std::fprintf(stderr, "unfreeze: cannot lock memory (%s), continuing\n",
                     std::strerror(errno));
    }

    handle_signals({SIGINT, SIGTERM}, request_stop);
    control::Controller controller(control::jobs_slice_cgroup(), max_budget);
    control::log_event("start", "", "unfreeze is watching the jobs it runs");

    Nanos next = now();
    while (!stop_requested) {
        controller.tick();
        next += seconds(1);
        sleep_until(next, &stop_requested);
    }
    controller.release();
    return 0;
}

} // namespace unfreeze::cli
