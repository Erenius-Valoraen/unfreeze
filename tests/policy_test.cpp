#include "control/budget.h"
#include "control/policy.h"

#include <gtest/gtest.h>

using namespace unfreeze;
using namespace unfreeze::control;

namespace {

constexpr std::uint64_t gib = 1ULL << 30;

JobView job(const std::string& unit, JobState state, double memory_gib, Nanos since,
            bool thrashing = false)
{
    JobView view;
    view.unit = unit;
    view.state = state;
    view.memory = static_cast<std::uint64_t>(memory_gib * gib);
    view.working_set = view.memory;
    view.since = since;
    view.thrashing = thrashing;
    return view;
}

SystemView machine(Nanos now = seconds(100))
{
    return {.now = now, .total = 16 * gib, .available = 4 * gib, .swap_free = 8 * gib};
}

} // namespace

TEST(Budget, KeepsAReserveForTheDesktop)
{
    Budget budget = compute_budget(machine(), 6 * gib);
    EXPECT_EQ(budget.reserve, 16 * gib / 10);
    // what the jobs hold, plus what's free, minus the reserve
    EXPECT_EQ(budget.limit, 6 * gib + 4 * gib - 16 * gib / 10);
}

TEST(Budget, ShrinksWhenTheDesktopIsAlreadyShort)
{
    SystemView short_machine = machine();
    short_machine.available = gib / 2;
    Budget budget = compute_budget(short_machine, 6 * gib);
    EXPECT_LT(budget.limit, 6 * gib); // the jobs have to give memory back
}

TEST(Policy, NothingToDoWhenAllIsCalm)
{
    std::vector<JobView> jobs = {job("a", JobState::running, 2, 0)};
    EXPECT_TRUE(decide(machine(), {.limit = 8 * gib}, jobs, {}).empty());
}

TEST(Policy, PausesTheLongestRunningJobWhenJobsThrash)
{
    std::vector<JobView> jobs = {job("old", JobState::running, 3, seconds(10)),
                                 job("new", JobState::running, 3, seconds(50), true)};
    auto actions = decide(machine(), {.limit = 5 * gib}, jobs, {});
    ASSERT_EQ(actions.size(), 1U);
    EXPECT_EQ(actions[0].kind, Action::Kind::pause);
    EXPECT_EQ(actions[0].unit, "old");
}

TEST(Policy, OnlyNotesAJobThatThrashesAlone)
{
    std::vector<JobView> jobs = {job("big", JobState::running, 6, 0, true)};
    auto actions = decide(machine(), {.limit = 5 * gib}, jobs, {});
    ASSERT_EQ(actions.size(), 1U);
    EXPECT_EQ(actions[0].kind, Action::Kind::note);
}

TEST(Policy, ResumesWhenThereIsRoom)
{
    std::vector<JobView> jobs = {job("a", JobState::running, 2, 0),
                                 job("b", JobState::paused, 0.1, seconds(90))};
    jobs[1].working_set = 2 * gib;
    auto actions = decide(machine(), {.limit = 8 * gib}, jobs, {});
    ASSERT_EQ(actions.size(), 1U);
    EXPECT_EQ(actions[0].kind, Action::Kind::resume);
    EXPECT_EQ(actions[0].unit, "b");
}

TEST(Policy, TakesTurnsWhenJobsDontFit)
{
    std::vector<JobView> jobs = {job("a", JobState::running, 4, seconds(10)),
                                 job("b", JobState::paused, 0.1, seconds(20))};
    jobs[1].working_set = 4 * gib;
    auto actions = decide(machine(seconds(100)), {.limit = 5 * gib}, jobs, {.slice = seconds(15)});
    ASSERT_EQ(actions.size(), 2U);
    EXPECT_EQ(actions[0].kind, Action::Kind::pause);
    EXPECT_EQ(actions[0].unit, "a");
    EXPECT_EQ(actions[1].kind, Action::Kind::resume);
    EXPECT_EQ(actions[1].unit, "b");
}

TEST(Policy, NeverResumesAJobTheUserHeld)
{
    std::vector<JobView> jobs = {job("a", JobState::held, 0.1, 0)};
    EXPECT_TRUE(decide(machine(), {.limit = 8 * gib}, jobs, {}).empty());
}
