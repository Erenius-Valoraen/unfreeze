#pragma once

#include "bench/machine.h"
#include "bench/stats.h"

#include <string>
#include <vector>

namespace unfreeze::bench {

struct BenchResult {
    Machine machine;
    std::string load;            // what ran, e.g. "memory hog, 11.2 GiB"
    std::string load_outcome;    // e.g. "exited with code 0", "killed by SIGKILL"
    std::uint64_t load_work = 0; // page writes done by the built-in hog
    std::vector<PhaseStats> phases;
};

// Prints a table with one column per phase.
void print_report(const BenchResult& result);

void write_json(const std::string& path, const BenchResult& result);

} // namespace unfreeze::bench
