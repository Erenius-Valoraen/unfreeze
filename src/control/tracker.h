#pragma once

#include "common/cgroup.h"
#include "control/model.h"

#include <map>
#include <vector>

namespace unfreeze::control {

// Follows every job in the jobs slice from tick to tick and turns raw
// counters into rates.
//
// Thrashing is detected from the refault rate, not from PSI: PSI misses
// most of the time a job loses once it no longer fits in memory.
class Tracker {
public:
    explicit Tracker(Cgroup slice) : slice_(std::move(slice)) {}

    // Reads every job's cgroup. Call once per tick.
    void update(Nanos now);

    const std::vector<JobView>& jobs() const { return views_; }
    const Cgroup* cgroup_of(const std::string& unit) const;
    std::uint64_t jobs_memory() const;

    // Records a state change we made ourselves, so `since` is exact.
    void mark(const std::string& unit, JobState state, Nanos now);

private:
    struct Entry {
        Cgroup cgroup;
        JobView view;
        std::uint64_t last_refaults = 0;
        Nanos last_cpu = 0;
        Nanos last_time = 0;
        int busy_ticks = 0;
        int calm_ticks = 0;
    };

    void sample(Entry& entry, Nanos now) const;

    Cgroup slice_;
    std::map<std::string, Entry> entries_;
    std::vector<JobView> views_;
};

} // namespace unfreeze::control
