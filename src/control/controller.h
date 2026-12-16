#pragma once

#include "control/policy.h"
#include "control/tracker.h"

#include <map>
#include <optional>

namespace unfreeze::control {

// One round per second: measure the machine and the jobs, set the budget,
// decide, act, and log every decision with its reason.
class Controller {
public:
    // `max_budget`, if set, caps what jobs may use together even when more is free.
    explicit Controller(Cgroup slice, std::optional<std::uint64_t> max_budget = std::nullopt);

    void tick();

    // Gives every job its memory back and lets paused jobs run again.
    // Jobs the user paused stay paused.
    void release();

private:
    SystemView look_at_system(Nanos now);
    void act(const Action& action, const SystemView& system);
    Nanos slice_length() const;

    Cgroup slice_;
    Tracker tracker_;
    std::optional<std::uint64_t> max_budget_;
    double squeeze_ = 0;
    Nanos last_stall_ = 0;
    Nanos last_tick_ = 0;
    Nanos recent_switch_cost_ = 0;
    Nanos last_change_ = 0; // when we last paused or resumed a job
    std::map<std::string, Nanos> last_note_;
};

} // namespace unfreeze::control
