#include "control/budget.h"

#include <algorithm>

namespace unfreeze::control {

namespace {

constexpr std::uint64_t gib = 1ULL << 30;
constexpr std::uint64_t smallest_limit = 256ULL << 20;

} // namespace

Budget compute_budget(const SystemView& system, std::uint64_t jobs_memory, double squeeze)
{
    Budget budget;
    budget.reserve = std::max(system.total / 10, gib);

    // available - reserve can be negative: the desktop is already short, so
    // the jobs have to give memory back.
    auto room = static_cast<double>(jobs_memory) + static_cast<double>(system.available) -
                static_cast<double>(budget.reserve);
    room *= 1.0 - std::clamp(squeeze, 0.0, 0.5);

    budget.limit = std::max(smallest_limit, static_cast<std::uint64_t>(std::max(room, 0.0)));
    return budget;
}

} // namespace unfreeze::control
