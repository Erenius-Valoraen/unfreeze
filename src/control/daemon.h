#pragma once

#include "common/cgroup.h"

#include <optional>
#include <string>
#include <vector>

namespace unfreeze::control {

// The daemon holds an exclusive lock on daemon_lock_path() while it runs.
bool daemon_running();

// Starts `unfreeze daemon` as a transient user service in session.slice,
// next to the desktop, with a little memory guaranteed so it keeps working
// under pressure.
void start_daemon(const std::string& self);

// The jobs slice's cgroup, created if needed.
Cgroup jobs_slice_cgroup();

// Finds a job by full unit name or any part of it, e.g. "ninja".
std::optional<std::string> find_job(const std::string& name);
std::vector<std::string> job_units();

} // namespace unfreeze::control
