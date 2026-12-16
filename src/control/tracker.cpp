#include "control/tracker.h"

#include "control/paths.h"

#include <algorithm>

namespace unfreeze::control {

namespace {

// Refaults only happen once memory is short, so a sustained rate above a
// few thousand pages a second means the job is losing most of its time.
constexpr double thrash_refaults = 2000;
constexpr double calm_refaults = 500;
constexpr int ticks_to_change = 3;

bool is_job(const std::string& name)
{
    return name.ends_with(".scope") || name.ends_with(".service");
}

} // namespace

void Tracker::update(Nanos now)
{
    std::map<std::string, Entry> current;
    for (const auto& name : slice_.children()) {
        if (!is_job(name)) {
            continue;
        }
        auto old = entries_.find(name);
        if (old != entries_.end()) {
            current.emplace(name, std::move(old->second));
        } else {
            Entry entry{Cgroup(slice_.path() + "/" + name), {}, 0, 0, 0, 0, 0};
            entry.view.unit = name;
            entry.view.since = now;
            entry.last_refaults = entry.cgroup.refaults();
            entry.last_cpu = entry.cgroup.system_cpu();
            entry.last_time = now;
            current.emplace(name, std::move(entry));
        }
    }
    entries_ = std::move(current);

    views_.clear();
    for (auto& [name, entry] : entries_) {
        sample(entry, now);
        views_.push_back(entry.view);
    }
}

void Tracker::sample(Entry& entry, Nanos now) const
{
    JobView& view = entry.view;
    const Cgroup& cg = entry.cgroup;

    JobState state =
        cg.frozen() ? (is_held(view.unit) ? JobState::held : JobState::paused) : JobState::running;
    if (state != view.state) {
        view.state = state;
        view.since = now;
    }

    double elapsed = to_seconds(now - entry.last_time);
    std::uint64_t refaults = cg.refaults();
    Nanos cpu = cg.system_cpu();
    if (elapsed > 0) {
        view.refaults_per_second = static_cast<double>(refaults - entry.last_refaults) / elapsed;
        view.kernel_cpu_share = to_seconds(cpu - entry.last_cpu) / elapsed;
    }
    entry.last_refaults = refaults;
    entry.last_cpu = cpu;
    entry.last_time = now;

    view.memory = cg.memory_current();
    view.swapped = cg.memory_swap_current();

    // Hysteresis: a few ticks in a row before we call it either way.
    bool busy = view.state == JobState::running && view.refaults_per_second > thrash_refaults;
    bool calm = view.refaults_per_second < calm_refaults;
    entry.busy_ticks = busy ? entry.busy_ticks + 1 : 0;
    entry.calm_ticks = calm ? entry.calm_ticks + 1 : 0;
    if (entry.busy_ticks >= ticks_to_change) {
        view.thrashing = true;
    } else if (entry.calm_ticks >= ticks_to_change || view.state != JobState::running) {
        view.thrashing = false;
    }

    // While thrashing, memory is only what it managed to keep, a lower bound
    // of what it needs. That's still better than nothing for deciding when
    // to resume it.
    if (view.state == JobState::running) {
        view.working_set = std::max(view.working_set, view.memory);
    }
}

const Cgroup* Tracker::cgroup_of(const std::string& unit) const
{
    auto it = entries_.find(unit);
    return it == entries_.end() ? nullptr : &it->second.cgroup;
}

std::uint64_t Tracker::jobs_memory() const
{
    std::uint64_t total = 0;
    for (const auto& view : views_) {
        if (view.state == JobState::running) {
            total += view.memory;
        }
    }
    return total;
}

void Tracker::mark(const std::string& unit, JobState state, Nanos now)
{
    auto it = entries_.find(unit);
    if (it != entries_.end()) {
        it->second.view.state = state;
        it->second.view.since = now;
        it->second.view.thrashing = false;
        it->second.busy_ticks = 0;
    }
}

} // namespace unfreeze::control
