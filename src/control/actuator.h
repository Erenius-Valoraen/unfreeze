#pragma once

#include "common/cgroup.h"

#include <cstdint>
#include <string>

namespace unfreeze::control {

// Pauses a job: freezes every process in it, then pushes its memory out to
// swap so the other jobs can use it. Skips the push when swap is too full
// to take it (freezing alone still stops the job from churning).
// Returns how long the push took.
Nanos pause_job(const std::string& unit, const Cgroup& cgroup, std::uint64_t swap_free);

void resume_job(const std::string& unit);

void stop_job(const std::string& unit);

// Puts the budget on the jobs' slice as memory.high. Small moves are
// skipped so the kernel isn't poked every second for nothing.
// Returns true if it changed.
bool apply_budget(const Cgroup& slice, std::uint64_t limit);

} // namespace unfreeze::control
