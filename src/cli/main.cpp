#include "cli/commands.h"

#include <cstdio>
#include <exception>

namespace {

constexpr const char* usage = R"(usage: unfreeze <command> [options]

Commands:
  (no command), tui
      Open the dashboard: what unfreeze is doing, and controls for everything.

  run [--] command...
      Run a heavy command under unfreeze. Its memory is capped so the desktop
      keeps a reserve, and if several jobs can't fit together they take turns
      instead of thrashing. Starts the daemon if it isn't running.

  status            Show the budget and every job's state.
  why [N]           Show the last N decisions and their reasons.
  pause JOB         Pause a job until you resume it.
  resume JOB        Resume a paused job.
  stop JOB          Stop a job.
  daemon [--max-budget SIZE]
                    Run the controller (started for you by run and tui).
                    --max-budget caps what all jobs may use together.

  bench [options] [-- command...]
      Measure how well the desktop keeps up while a heavy job runs. Without
      a command, the job is a built-in memory hog.

      --pattern NAME   how the hog grows: burst, ramp (default), plateau or leak
      --grow SEC       how long the hog takes to reach full size
      --size SIZE      memory the hog uses (default: what's available + 1/4 of RAM)
      --baseline SEC   quiet measurement before the job (default 20)
      --limit SEC      stop the job after this long (default 30)
      --recovery SEC   measurement after the job ends (default 15)
      --slice SLICE    systemd slice the probe runs in (default session.slice)
      --load-slice SLICE  systemd slice the job runs in (default app.slice)
      --contain        cap the job's memory at what's free when it starts
      --json FILE      also write the results as JSON
      --yes            skip the 5 second countdown

  help
      Show this message.
)";

} // namespace

int main(int argc, char** argv)
{
    using namespace unfreeze::cli;

    std::vector<std::string> words(argv + 1, argv + argc);
    if (words.empty()) {
        words.push_back("tui");
    }
    if (words[0] == "help" || words[0] == "--help" || words[0] == "-h") {
        std::fputs(usage, stdout);
        return 0;
    }

    std::string command = words[0];
    Args args({words.begin() + 1, words.end()});
    try {
        if (command == "bench") {
            return bench_command(args);
        }
        if (command == "run") {
            return run_command(args);
        }
        if (command == "daemon") {
            return daemon_command(args);
        }
        if (command == "status") {
            return status_command(args);
        }
        if (command == "why") {
            return why_command(args);
        }
        if (command == "pause") {
            return pause_command(args);
        }
        if (command == "resume") {
            return resume_command(args);
        }
        if (command == "stop") {
            return stop_command(args);
        }
        if (command == "tui") {
            return tui_command(args);
        }
        if (command == "probe") {
            return probe_command(args);
        }
        if (command == "hog") {
            return hog_command(args);
        }
        throw UsageError("unknown command: " + command);
    } catch (const UsageError& error) {
        std::fprintf(stderr, "unfreeze: %s\nRun 'unfreeze help' for usage.\n", error.what());
        return 2;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "unfreeze: %s\n", error.what());
        return 1;
    }
}
