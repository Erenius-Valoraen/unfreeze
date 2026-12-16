#pragma once

#include <cstdint>
#include <string>

namespace unfreeze::bench {

// The machine a run happened on, so results can be compared fairly.
struct Machine {
    std::string kernel;
    unsigned cpus = 0;
    std::uint64_t memory = 0;
    std::uint64_t swap = 0;
};

Machine describe_machine();

} // namespace unfreeze::bench
