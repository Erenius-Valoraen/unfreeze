#pragma once

#include "bench/hog.h"
#include "cli/args.h"

namespace unfreeze::cli {

// Reads a hog pattern name ("ramp") given after `flag`.
bench::Pattern pattern_value(Args& args, const std::string& flag);

int bench_command(Args& args);

// Used by bench, not meant to be run by hand.
int probe_command(Args& args);
int hog_command(Args& args);

} // namespace unfreeze::cli
