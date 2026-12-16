#pragma once

#include "cli/args.h"

namespace unfreeze::cli {

int bench_command(Args& args);

// Used by bench, not meant to be run by hand.
int probe_command(Args& args);
int hog_command(Args& args);

} // namespace unfreeze::cli
