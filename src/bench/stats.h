#pragma once

#include "bench/frame.h"
#include "common/psi.h"

#include <span>
#include <string>
#include <vector>

namespace unfreeze::bench {

constexpr Nanos hitch_threshold = milliseconds(100); // a stutter you notice
constexpr Nanos freeze_threshold = seconds(1);       // feels frozen

// How the probe fared during one phase of a run (baseline, load, recovery).
struct PhaseStats {
    std::string name;
    Nanos duration = 0;
    std::size_t frames = 0;
    std::size_t late_frames = 0; // took longer than one frame period
    std::size_t hitches = 0;
    std::size_t freezes = 0;
    double median_ms = 0;
    double p99_ms = 0;
    double worst_ms = 0;
    long major_faults = 0;
    Pressure stalls;             // system-wide PSI stall time during the phase
    std::uint64_t oom_kills = 0; // processes the kernel OOM killer killed
};

// The value below which `fraction` of `values` fall (nearest-rank method).
double percentile(std::vector<double> values, double fraction);

// Summarizes the frames scheduled between `start` and `end`.
PhaseStats summarize(std::string name, std::span<const Frame> frames, Nanos start, Nanos end,
                     Nanos period);

} // namespace unfreeze::bench
