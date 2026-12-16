#pragma once

#include <csignal>
#include <cstdint>

namespace unfreeze {

// Time in nanoseconds on CLOCK_MONOTONIC. Every process on the machine shares
// this clock, so timestamps taken by the probe line up with the bench's.
using Nanos = std::int64_t;

constexpr Nanos milliseconds(std::int64_t ms) { return ms * 1'000'000; }
constexpr Nanos seconds(std::int64_t s) { return s * 1'000'000'000; }
constexpr double to_ms(Nanos t) { return static_cast<double>(t) / 1e6; }
constexpr double to_seconds(Nanos t) { return static_cast<double>(t) / 1e9; }

Nanos now();

// Sleeps until `deadline`. Returns false if a signal handler set `*stop`.
bool sleep_until(Nanos deadline, const volatile std::sig_atomic_t* stop = nullptr);

} // namespace unfreeze
