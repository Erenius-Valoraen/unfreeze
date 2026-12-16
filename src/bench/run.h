#pragma once

#include "bench/hog.h"
#include "common/clock.h"

#include <cstdint>
#include <string>
#include <vector>

namespace unfreeze::bench {

struct BenchOptions {
    std::vector<std::string> command; // the load; empty means the built-in hog
    std::uint64_t hog_bytes = 0;
    Pattern pattern = Pattern::ramp;
    Nanos grow_time = 0;
    Nanos baseline = seconds(20);              // quiet measurement before the load
    Nanos limit = seconds(30);                 // the load is stopped after this long
    Nanos recovery = seconds(15);              // measurement after the load ends
    std::string probe_slice = "session.slice"; // where the compositor lives
    std::string load_slice = "app.slice";      // where apps live
    std::string json_path;
    bool skip_countdown = false;
    // Cap the load's memory at what was available when it started, so it
    // has to reclaim its own memory instead of everyone else's.
    bool contain = false;
};

// Runs a whole benchmark: starts the probe, measures a quiet baseline, runs
// the load, measures recovery, then prints the results.
int run_bench(const BenchOptions& options);

} // namespace unfreeze::bench
