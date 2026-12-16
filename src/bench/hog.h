#pragma once

#include <cstdint>

namespace unfreeze::bench {

struct HogOptions {
    std::uint64_t bytes = 0;
    unsigned threads = 4;
};

// A stand-in for a big build: allocates `bytes` of memory, fills it with
// data that compresses about as well as a compiler's heap, then keeps
// writing to random pages so all of it stays in use. Runs until killed.
void run_hog(const HogOptions& options);

} // namespace unfreeze::bench
