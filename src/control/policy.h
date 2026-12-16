#pragma once

#include "control/model.h"

#include <string>
#include <vector>

namespace unfreeze::control {

struct Action {
    enum class Kind { pause, resume, note };
    Kind kind;
    std::string unit;
    std::string reason; // one sentence, shown to the user
};

struct PolicyConfig {
    Nanos slice = seconds(15); // how long jobs take turns when they can't all fit
};

// Decides what to do this tick. Pure: no side effects, easy to test.
//
// 1. Jobs that thrash while others run: pause the one that has run longest,
//    so the rest fit. Thrashing wastes far more than pausing costs.
// 2. A paused job resumes when the budget has room for its working set.
// 3. Jobs that can't fit together take turns, one slice at a time.
// 4. A job that thrashes on its own can't be helped by pausing; we say so.
std::vector<Action> decide(const SystemView& system, const Budget& budget,
                           const std::vector<JobView>& jobs, const PolicyConfig& config);

} // namespace unfreeze::control
