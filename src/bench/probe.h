#pragma once

#include "common/clock.h"

#include <string>

namespace unfreeze::bench {

struct ProbeOptions {
    Nanos period = milliseconds(16); // one frame at about 60 Hz
    std::string workset_path;
    std::string out_path;
};

// Behaves like a compositor: wakes up every frame, touches its working set,
// and records how late each frame finished. Runs until SIGTERM or SIGINT,
// then writes the frames to `out_path`.
void run_probe(const ProbeOptions& options);

} // namespace unfreeze::bench
