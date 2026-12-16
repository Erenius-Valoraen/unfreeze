#pragma once

#include <initializer_list>

namespace unfreeze {

// Calls `handler` when any of `signals` arrives. Blocking calls such as sleeps
// and poll() then return early with EINTR instead of being restarted, so the
// code waiting in them gets a chance to notice and stop.
void handle_signals(std::initializer_list<int> signals, void (*handler)(int));

} // namespace unfreeze
