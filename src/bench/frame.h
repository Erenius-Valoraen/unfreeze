#pragma once

#include "common/clock.h"

namespace unfreeze::bench {

// One frame of the probe.
struct Frame {
    Nanos scheduled = 0;   // when the frame should have started
    Nanos done = 0;        // when its work actually finished
    long major_faults = 0; // page faults in the frame that had to wait for disk or swap

    // How long the frame took from when it was due. On an idle machine this
    // is well under a millisecond; during a freeze it can be seconds.
    Nanos delay() const { return done - scheduled; }
};

} // namespace unfreeze::bench
