#pragma once

#include "control/model.h"

namespace unfreeze::control {

// How much memory the jobs may use together: what they hold now plus what
// is still free, minus a reserve for the desktop (10% of RAM, at least
// 1 GiB). `squeeze` (0 to 0.5) tightens it further while the desktop is
// stalling anyway.
//
// The limit goes on the jobs' slice as memory.high. A job that grows past
// it has to reclaim its own memory, so the desktop doesn't pay for it.
Budget compute_budget(const SystemView& system, std::uint64_t jobs_memory, double squeeze = 0);

} // namespace unfreeze::control
