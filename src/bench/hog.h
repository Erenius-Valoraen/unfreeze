#pragma once

#include "common/clock.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace unfreeze::bench {

// How the hog's memory grows over time.
//
//   burst    takes everything at once
//   ramp     grows steadily, like a build working its way into big files
//   plateau  grows like ramp, but holds whenever memory pressure is high, so
//            it hovers just under the limit: the long-thrash case
//   leak     grows steadily and never touches old memory again, like a leak
enum class Pattern { burst, ramp, plateau, leak };

std::optional<Pattern> parse_pattern(std::string_view name);
const char* pattern_name(Pattern pattern);

// How long each pattern takes to reach its full size, unless told otherwise.
Nanos default_grow_time(Pattern pattern);

struct HogOptions {
    std::uint64_t bytes = 0;
    Pattern pattern = Pattern::burst;
    Nanos grow_time = 0;
    unsigned threads = 4;
    // If set, the number of page writes done so far is written here a few
    // times a second, as a measure of how much work the hog got done.
    std::string progress_path;
};

// A stand-in for a heavy job. Grows to `bytes` following `pattern`, filling
// memory with data that compresses about as well as a compiler's heap. Except
// for leak, worker threads keep writing to random pages so all of it stays in
// use. Runs until killed.
void run_hog(const HogOptions& options);

} // namespace unfreeze::bench
