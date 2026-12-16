#include "cli/commands.h"
#include "common/process.h"
#include "common/signals.h"
#include "control/daemon.h"
#include "control/events.h"
#include "control/paths.h"

#include <unistd.h>

#include <cctype>
#include <cstdio>
#include <filesystem>

namespace unfreeze::cli {

namespace {

// "ninja" from "/usr/bin/ninja", safe to put in a unit name.
std::string short_name(const std::string& program)
{
    std::string name;
    for (char c : std::filesystem::path(program).filename().string()) {
        if (std::isalnum(static_cast<unsigned char>(c)) || c == '_') {
            name += c;
        }
        if (name.size() == 20) {
            break;
        }
    }
    return name.empty() ? "job" : name;
}

// The job gets Ctrl-C from the terminal itself; we just wait for it to end.
// A handler, not SIG_IGN: ignored signals would stay ignored in the child.
void ignore(int) {}

} // namespace

int run_command(Args& args)
{
    std::vector<std::string> command = args.rest();
    if (!command.empty() && command.front() == "--") {
        command.erase(command.begin());
    }
    if (command.empty()) {
        throw UsageError("run needs a command, e.g. unfreeze run make -j16");
    }

    if (!control::daemon_running()) {
        control::start_daemon(std::filesystem::read_symlink("/proc/self/exe"));
        std::fputs("unfreeze: started the daemon\n", stderr);
    }

    std::string unit =
        "unfreeze-job-" + short_name(command.front()) + "-" + std::to_string(getpid()) + ".scope";
    std::string shown = std::filesystem::path(command.front()).filename();
    for (std::size_t i = 1; i < command.size() && shown.size() < 60; ++i) {
        shown += " " + command[i];
    }
    control::log_event("start", unit, "started " + shown);

    handle_signals({SIGINT, SIGQUIT}, ignore);
    pid_t pid = spawn_in_scope(unit, control::jobs_slice, command);
    ExitStatus status = wait_for(pid);
    control::log_event("end", unit, "finished: " + describe(status));
    return status.signaled ? 128 + status.code : status.code;
}

} // namespace unfreeze::cli
