#pragma once

#include "tui/snapshot.h"

#include <string>
#include <vector>

namespace unfreeze::tui {

// What unfreeze is doing right now, as a few plain sentences.
std::vector<std::string> explain(const Snapshot& snapshot);

} // namespace unfreeze::tui
