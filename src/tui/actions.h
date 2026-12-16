#pragma once

#include "control/model.h"

#include <string>

namespace unfreeze::tui {

// What the dashboard's keys do. Each one also goes into the decision log.

void start_daemon_if_needed();
void toggle_daemon(bool running);

// Runs `command` through sh as a background service under unfreeze. Its
// output goes to a log file next to the other runtime files.
// Returns the unit name.
std::string start_job(const std::string& command);

void toggle_pause(const control::JobView& job);
void stop(const control::JobView& job);

// Starts `unfreeze bench` in the background, writing to benchmark_log().
void start_benchmark();
std::string benchmark_log();

} // namespace unfreeze::tui
