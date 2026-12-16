#include "bench/stats.h"

#include <algorithm>
#include <cmath>

namespace unfreeze::bench {

double percentile(std::vector<double> values, double fraction)
{
    if (values.empty()) {
        return 0;
    }
    std::sort(values.begin(), values.end());
    auto rank = static_cast<std::size_t>(std::ceil(fraction * static_cast<double>(values.size())));
    return values[std::clamp<std::size_t>(rank, 1, values.size()) - 1];
}

PhaseStats summarize(std::string name, std::span<const Frame> frames, Nanos start, Nanos end,
                     Nanos period)
{
    PhaseStats stats;
    stats.name = std::move(name);
    stats.duration = end - start;

    std::vector<double> delays_ms;
    for (const auto& frame : frames) {
        if (frame.scheduled < start || frame.scheduled >= end) {
            continue;
        }
        Nanos delay = frame.delay();
        delays_ms.push_back(to_ms(delay));
        stats.late_frames += delay > period;
        stats.hitches += delay > hitch_threshold;
        stats.freezes += delay > freeze_threshold;
        stats.major_faults += frame.major_faults;
    }

    stats.frames = delays_ms.size();
    stats.median_ms = percentile(delays_ms, 0.5);
    stats.p99_ms = percentile(delays_ms, 0.99);
    stats.worst_ms = delays_ms.empty() ? 0 : *std::max_element(delays_ms.begin(), delays_ms.end());
    return stats;
}

} // namespace unfreeze::bench
