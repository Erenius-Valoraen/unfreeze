#include "control/actuator.h"

#include "common/process.h"

#include <cmath>

namespace unfreeze::control {

namespace {

constexpr std::uint64_t reclaim_chunk = 128ULL << 20;
constexpr std::uint64_t small_enough = 32ULL << 20;
constexpr Nanos reclaim_time_limit = seconds(10);
constexpr int anon_only = 200; // swappiness: push anonymous memory, it's what jobs hold

void systemctl(const char* verb, const std::string& unit)
{
    wait_for(spawn({"systemctl", "--user", verb, unit}));
}

} // namespace

Nanos pause_job(const std::string& unit, const Cgroup& cgroup, std::uint64_t swap_free)
{
    systemctl("freeze", unit);

    Nanos start = now();
    if (cgroup.memory_current() > swap_free) {
        return 0;
    }
    // Reclaim in chunks so we can stop once it stops making progress. A
    // frozen job's pages still look recently used, so the first rounds can
    // come back short; give it a few tries before giving up.
    int stuck = 0;
    while (cgroup.memory_current() > small_enough && now() - start < reclaim_time_limit &&
           stuck < 4) {
        std::uint64_t before = cgroup.memory_current();
        cgroup.reclaim(reclaim_chunk, anon_only);
        stuck = cgroup.memory_current() < before ? 0 : stuck + 1;
    }
    return now() - start;
}

void resume_job(const std::string& unit) { systemctl("thaw", unit); }

void stop_job(const std::string& unit) { systemctl("stop", unit); }

bool apply_budget(const Cgroup& slice, std::uint64_t limit)
{
    auto current = slice.memory_high();
    if (current) {
        double change = std::abs(static_cast<double>(limit) - static_cast<double>(*current));
        if (change < 0.02 * static_cast<double>(*current)) {
            return false;
        }
    }
    slice.set_memory_high(limit);
    return true;
}

} // namespace unfreeze::control
