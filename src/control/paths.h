#pragma once

#include <string>

namespace unfreeze::control {

// Every job unfreeze manages runs in its own unit inside this slice.
constexpr const char* jobs_slice = "unfreeze-jobs.slice";
constexpr const char* daemon_unit = "unfreezed.service";

// $XDG_RUNTIME_DIR/unfreeze, created on first use.
std::string runtime_dir();
std::string events_path();
std::string daemon_lock_path();

// A job the user paused by hand stays paused until they resume it. The
// marker is a file, so the daemon, the CLI and the TUI all see it.
bool is_held(const std::string& unit);
void set_held(const std::string& unit, bool held);

} // namespace unfreeze::control
