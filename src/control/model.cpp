#include "control/model.h"

namespace unfreeze::control {

const char* state_name(JobState state)
{
    switch (state) {
    case JobState::running:
        return "running";
    case JobState::paused:
        return "paused";
    case JobState::held:
        return "held";
    }
    return "?";
}

} // namespace unfreeze::control
