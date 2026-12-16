#pragma once

#include "bench/frame.h"

#include <string>
#include <vector>

namespace unfreeze::bench {

// The probe hands its frames to the bench through a small CSV file.
void write_frames(const std::string& path, const std::vector<Frame>& frames);
std::vector<Frame> read_frames(const std::string& path);

} // namespace unfreeze::bench
