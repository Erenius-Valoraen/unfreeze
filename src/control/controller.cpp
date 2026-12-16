#include "control/controller.h"

#include "common/meminfo.h"
#include "common/psi.h"
#include "common/size.h"
#include "control/actuator.h"
#include "control/budget.h"
#include "control/events.h"

#include <algorithm>

namespace unfreeze::control {

namespace {

constexpr Nanos note_interval = seconds(60);
constexpr Nanos settle_time = seconds(10);

} // namespace

Controller::Controller(Cgroup slice, std::optional<std::uint64_t> max_budget)
    : slice_(slice), tracker_(std::move(slice)), max_budget_(max_budget)
{
    last_stall_ = read_pressure().memory.some;
    last_tick_ = now();
}

SystemView Controller::look_at_system(Nanos when)
{
    MemInfo memory = read_meminfo();
    Nanos stall = read_pressure().memory.some;
    double elapsed = static_cast<double>(std::max<Nanos>(when - last_tick_, 1));
    SystemView system{
        .now = when,
        .total = memory.total,
        .available = memory.available,
        .swap_free = memory.swap_free,
        .desktop_stall_share = static_cast<double>(stall - last_stall_) / elapsed,
    };
    last_stall_ = stall;
    last_tick_ = when;
    return system;
}

Nanos Controller::slice_length() const
{
    // Long enough that switching costs at most ~5% of the time.
    return std::max(seconds(15), 20 * recent_switch_cost_);
}

void Controller::tick()
{
    Nanos when = now();
    tracker_.update(when);
    SystemView system = look_at_system(when);

    // If the desktop is stalling anyway, squeeze the jobs harder; relax
    // slowly once it's calm.
    bool have_jobs = !tracker_.jobs().empty();
    squeeze_ = have_jobs && system.desktop_stall_share > 0.05 ? std::min(squeeze_ + 0.05, 0.5)
                                                              : std::max(squeeze_ - 0.01, 0.0);

    Budget budget = compute_budget(system, tracker_.jobs_memory(), squeeze_);
    if (max_budget_) {
        budget.limit = std::min(budget.limit, *max_budget_);
    }
    if (have_jobs && apply_budget(slice_, budget.limit)) {
        log_event("budget", "",
                  "jobs may use " + format_size(budget.limit) + " together; " +
                      format_size(budget.reserve) + " stays free for the desktop");
    }

    for (const Action& action :
         decide(system, budget, tracker_.jobs(), PolicyConfig{.slice = slice_length()})) {
        act(action, system);
    }
}

void Controller::act(const Action& action, const SystemView& system)
{
    switch (action.kind) {
    case Action::Kind::pause:
        if (const Cgroup* cgroup = tracker_.cgroup_of(action.unit)) {
            recent_switch_cost_ = pause_job(action.unit, *cgroup, system.swap_free);
            tracker_.mark(action.unit, JobState::paused, now());
            last_change_ = now();
            log_event("pause", action.unit, action.reason);
        }
        break;
    case Action::Kind::resume:
        resume_job(action.unit);
        tracker_.mark(action.unit, JobState::running, now());
        last_change_ = now();
        log_event("resume", action.unit, action.reason);
        break;
    case Action::Kind::note:
        // Right after a pause or resume the rates still describe the old
        // situation; only speak up once things have settled.
        if (system.now - last_change_ >= settle_time &&
            system.now - last_note_[action.unit] >= note_interval) {
            last_note_[action.unit] = system.now;
            log_event("note", action.unit, action.reason);
        }
        break;
    }
}

void Controller::release()
{
    for (const auto& job : tracker_.jobs()) {
        if (job.state == JobState::paused) {
            resume_job(job.unit);
        }
    }
    slice_.set_memory_high(std::nullopt);
    log_event("stop", "", "unfreeze stopped; jobs run without limits now");
}

} // namespace unfreeze::control
