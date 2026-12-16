#include "bench/stats.h"

#include <gtest/gtest.h>

using namespace unfreeze;
using namespace unfreeze::bench;

namespace {

Frame frame_at(Nanos scheduled, Nanos delay) { return {scheduled, scheduled + delay, 0}; }

} // namespace

TEST(Stats, Percentile)
{
    EXPECT_EQ(percentile({}, 0.5), 0);
    EXPECT_EQ(percentile({5}, 0.99), 5);
    EXPECT_EQ(percentile({4, 1, 3, 2}, 0.5), 2);
    EXPECT_EQ(percentile({4, 1, 3, 2}, 0.99), 4);
}

TEST(Stats, CountsLateFramesHitchesAndFreezes)
{
    std::vector<Frame> frames = {
        frame_at(seconds(1), milliseconds(1)),
        frame_at(seconds(2), milliseconds(30)),   // late
        frame_at(seconds(3), milliseconds(250)),  // late, hitch
        frame_at(seconds(4), milliseconds(2500)), // late, hitch, freeze
    };
    auto stats = summarize("load", frames, 0, seconds(10), milliseconds(16));

    EXPECT_EQ(stats.frames, 4U);
    EXPECT_EQ(stats.late_frames, 3U);
    EXPECT_EQ(stats.hitches, 2U);
    EXPECT_EQ(stats.freezes, 1U);
    EXPECT_DOUBLE_EQ(stats.worst_ms, 2500);
}

TEST(Stats, OnlyCountsFramesInsideThePhase)
{
    std::vector<Frame> frames = {frame_at(seconds(1), 0), frame_at(seconds(5), 0),
                                 frame_at(seconds(9), 0)};
    auto stats = summarize("baseline", frames, seconds(2), seconds(9), milliseconds(16));
    EXPECT_EQ(stats.frames, 1U);
}
