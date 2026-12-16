#include "common/process.h"

#include "common/error.h"
#include "common/unique_fd.h"

#include <poll.h>
#include <spawn.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <cstring>

extern char** environ;

namespace unfreeze {

std::string describe(ExitStatus status)
{
    if (status.signaled) {
        return std::string("killed by SIG") + sigabbrev_np(status.code);
    }
    return "exited with code " + std::to_string(status.code);
}

pid_t spawn(const std::vector<std::string>& argv)
{
    std::vector<char*> c_argv;
    for (const auto& arg : argv) {
        c_argv.push_back(const_cast<char*>(arg.c_str()));
    }
    c_argv.push_back(nullptr);

    pid_t pid = 0;
    int error = posix_spawnp(&pid, c_argv[0], nullptr, nullptr, c_argv.data(), environ);
    if (error != 0) {
        errno = error;
        throw_errno("cannot start " + argv[0]);
    }
    return pid;
}

pid_t spawn_in_scope(const std::string& unit, const std::string& slice,
                     const std::vector<std::string>& argv,
                     const std::vector<std::string>& properties)
{
    // systemd-run asks the user's systemd to create the scope, moves itself
    // into it, then execs the command. So the pid we get back ends up being
    // the command itself.
    std::vector<std::string> command = {
        "systemd-run", "--user",           "--scope",        "--quiet",
        "--collect",   "--slice=" + slice, "--unit=" + unit, "--",
    };
    for (const auto& property : properties) {
        command.insert(command.end() - 1, "--property=" + property);
    }
    command.insert(command.end(), argv.begin(), argv.end());
    return spawn(command);
}

std::optional<ExitStatus> wait_until(pid_t pid, Nanos deadline,
                                     const volatile std::sig_atomic_t* stop)
{
    // A pidfd is a file descriptor that becomes readable when the process
    // exits, so we can wait on it with poll() and a timeout.
    // Called through syscall() because glibc's <sys/pidfd.h> is missing its
    // extern "C" wrapper in some versions, which breaks linking from C++.
    UniqueFd pidfd(static_cast<int>(syscall(SYS_pidfd_open, pid, 0)));
    if (!pidfd.valid()) {
        throw_errno("pidfd_open");
    }

    while (!(stop && *stop)) {
        Nanos left = deadline - now();
        if (left <= 0) {
            return std::nullopt;
        }
        pollfd watch{.fd = pidfd.get(), .events = POLLIN, .revents = 0};
        int timeout_ms = static_cast<int>(std::min(left / milliseconds(1) + 1, Nanos{1000}));

        int ready = poll(&watch, 1, timeout_ms);
        if (ready > 0) {
            return wait_for(pid);
        }
        if (ready < 0 && errno != EINTR) {
            throw_errno("poll");
        }
    }
    return std::nullopt;
}

ExitStatus wait_for(pid_t pid)
{
    int status = 0;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) {
            throw_errno("waitpid");
        }
    }
    if (WIFSIGNALED(status)) {
        return {.signaled = true, .code = WTERMSIG(status)};
    }
    return {.signaled = false, .code = WEXITSTATUS(status)};
}

void stop_scope(const std::string& unit)
{
    // Stopping the unit kills everything in its cgroup, including children
    // the command started, which killing one pid wouldn't do.
    wait_for(spawn({"systemctl", "--user", "stop", "--quiet", unit + ".scope"}));
}

} // namespace unfreeze
