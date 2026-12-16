#include "control/policy.h"

#include "common/size.h"

#include <algorithm>

namespace unfreeze::control {

namespace {

const JobView* longest_running(const std::vector<JobView>& jobs)
{
    const JobView* best = nullptr;
    for (const auto& job : jobs) {
        if (job.state == JobState::running && (!best || job.since < best->since)) {
            best = &job;
        }
    }
    return best;
}

const JobView* longest_waiting(const std::vector<JobView>& jobs)
{
    const JobView* best = nullptr;
    for (const auto& job : jobs) {
        if (job.state == JobState::paused && (!best || job.since < best->since)) {
            best = &job;
        }
    }
    return best;
}

} // namespace

std::vector<Action> decide(const SystemView& system, const Budget& budget,
                           const std::vector<JobView>& jobs, const PolicyConfig& config)
{
    std::size_t running = 0;
    std::uint64_t running_memory = 0;
    const JobView* thrashing = nullptr;
    for (const auto& job : jobs) {
        if (job.state == JobState::running) {
            ++running;
            running_memory += job.memory;
            if (job.thrashing && !thrashing) {
                thrashing = &job;
            }
        }
    }

    if (thrashing && running >= 2) {
        const JobView* victim = longest_running(jobs);
        return {{Action::Kind::pause, victim->unit,
                 display_name(thrashing->unit) +
                     " is thrashing because the running jobs don't fit in " +
                     format_size(budget.limit) + "; pausing " + display_name(victim->unit) +
                     ", which has run longest, until there's room"}};
    }
    if (thrashing) {
        return {{Action::Kind::note, thrashing->unit,
                 display_name(thrashing->unit) + " needs more than the " +
                     format_size(budget.limit) +
                     " the desktop can spare, so it runs slowly; the desktop stays safe"}};
    }

    const JobView* waiting = longest_waiting(jobs);
    if (!waiting) {
        return {};
    }
    std::uint64_t needed = waiting->working_set + waiting->working_set / 10;
    if (running_memory + needed <= budget.limit) {
        return {{Action::Kind::resume, waiting->unit,
                 "there's room again: " + format_size(budget.limit - running_memory) +
                     " free in the budget, " + display_name(waiting->unit) + " needs about " +
                     format_size(waiting->working_set)}};
    }

    const JobView* oldest = longest_running(jobs);
    if (oldest && system.now - waiting->since >= config.slice &&
        system.now - oldest->since >= config.slice) {
        std::string turn = "taking turns: " + display_name(waiting->unit) + " and " +
                           display_name(oldest->unit) +
                           " don't fit together, so they run one at a time";
        return {{Action::Kind::pause, oldest->unit, turn},
                {Action::Kind::resume, waiting->unit, turn}};
    }
    return {};
}

} // namespace unfreeze::control
