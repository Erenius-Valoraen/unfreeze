#include "common/clock.h"

#include <cerrno>
#include <ctime>

namespace unfreeze {

Nanos now()
{
    timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return seconds(ts.tv_sec) + ts.tv_nsec;
}

bool sleep_until(Nanos deadline, const volatile std::sig_atomic_t* stop)
{
    timespec ts{};
    ts.tv_sec = deadline / seconds(1);
    ts.tv_nsec = deadline % seconds(1);

    while (!(stop && *stop)) {
        // TIMER_ABSTIME wakes us at a fixed point in time, so a late wakeup
        // doesn't push every later one back too. A signal interrupts the
        // sleep with EINTR, which is when we check `stop` again.
        if (clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &ts, nullptr) != EINTR) {
            return true;
        }
    }
    return false;
}

} // namespace unfreeze
