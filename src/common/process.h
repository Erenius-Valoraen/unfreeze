#pragma once

#include "common/clock.h"

#include <sys/types.h>

#include <optional>
#include <string>
#include <vector>

namespace unfreeze {

struct ExitStatus {
    bool signaled = false; // killed by a signal rather than exiting
    int code = 0;          // the exit code, or the signal number if signaled
};

// "exited with code 0", "killed by SIGKILL".
std::string describe(ExitStatus status);

// Starts `argv` as a child process. argv[0] is looked up in PATH.
pid_t spawn(const std::vector<std::string>& argv);

// Runs `argv` to completion and returns what it printed on stdout.
std::string capture(const std::vector<std::string>& argv);

// Starts `argv` in a new systemd scope called `unit`, placed under `slice`.
// The scope is its own cgroup, so the kernel tracks its memory, CPU and
// pressure separately from everything else. `properties` are extra unit
// settings such as "MemoryHigh=4G".
pid_t spawn_in_scope(const std::string& unit, const std::string& slice,
                     const std::vector<std::string>& argv,
                     const std::vector<std::string>& properties = {});

// Waits for the child `pid` to exit. Returns nothing if `deadline` passes or a
// signal handler sets `*stop` first; the child is then still running.
std::optional<ExitStatus> wait_until(pid_t pid, Nanos deadline,
                                     const volatile std::sig_atomic_t* stop);

// Waits for the child `pid` to exit, however long that takes.
ExitStatus wait_for(pid_t pid);

// Kills every process in a scope started by spawn_in_scope().
void stop_scope(const std::string& unit);

} // namespace unfreeze
