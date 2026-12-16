#pragma once

#include "common/clock.h"

#include <cstdint>
#include <string>

namespace unfreeze::control {

enum class JobState {
    running,
    paused, // paused by unfreeze, will be resumed when there's room
    held,   // paused by the user, left alone until they resume it
};

const char* state_name(JobState state);

// "ninja-4821" for "unfreeze-job-ninja-4821.scope".
inline std::string display_name(const std::string& unit)
{
    std::string name = unit.starts_with("unfreeze-job-") ? unit.substr(13) : unit;
    return name.substr(0, name.rfind('.'));
}

// What the policy knows about one job at one moment.
struct JobView {
    std::string unit;
    JobState state = JobState::running;
    std::uint64_t memory = 0;      // resident now
    std::uint64_t swapped = 0;     // in swap now
    std::uint64_t working_set = 0; // largest memory seen while it was running
    double refaults_per_second = 0;
    double kernel_cpu_share = 0; // of one CPU
    bool thrashing = false;      // sustained, not a single spike
    Nanos since = 0;             // when it last started running or was paused
};

// What the policy knows about the machine.
struct SystemView {
    Nanos now = 0;
    std::uint64_t total = 0;
    std::uint64_t available = 0;
    std::uint64_t swap_free = 0;
    double desktop_stall_share = 0; // system-wide memory "some", last tick
};

// The memory all jobs may use together, and what's kept back for the desktop.
struct Budget {
    std::uint64_t reserve = 0;
    std::uint64_t limit = 0;
};

} // namespace unfreeze::control
