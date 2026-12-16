#include "bench/probe.h"

#include "bench/frame.h"
#include "bench/samples.h"
#include "bench/workset.h"
#include "common/signals.h"

#include <sys/prctl.h>
#include <sys/resource.h>

#include <vector>

namespace unfreeze::bench {

namespace {

volatile std::sig_atomic_t stop_requested = 0;

void request_stop(int) { stop_requested = 1; }

// Major faults are page faults that had to wait for a disk read or a swap-in,
// as opposed to minor ones that were satisfied from memory.
long major_faults_so_far()
{
    rusage usage{};
    getrusage(RUSAGE_THREAD, &usage);
    return usage.ru_majflt;
}

} // namespace

void run_probe(const ProbeOptions& options)
{
    // A distinct thread name lets tracing tools pick out the probe.
    prctl(PR_SET_NAME, "ufz-probe");
    handle_signals({SIGTERM, SIGINT}, request_stop);
    Workset workset(options.workset_path);

    std::vector<Frame> frames;
    frames.reserve(static_cast<std::size_t>(seconds(3600) / options.period));

    Nanos next = now();
    long faults_before = major_faults_so_far();

    while (sleep_until(next, &stop_requested)) {
        workset.touch();

        Nanos done = now();
        long faults = major_faults_so_far();
        frames.push_back({.scheduled = next, .done = done, .major_faults = faults - faults_before});
        faults_before = faults;

        // Like a compositor, skip the frames we're already too late for
        // rather than rushing to catch up on them.
        do {
            next += options.period;
        } while (next <= done);
    }

    write_frames(options.out_path, frames);
}

} // namespace unfreeze::bench
