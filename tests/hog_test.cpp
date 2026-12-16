#include "bench/hog.h"

#include <gtest/gtest.h>

using namespace unfreeze;
using namespace unfreeze::bench;

TEST(Hog, PatternNamesRoundTrip)
{
    for (auto pattern : {Pattern::burst, Pattern::ramp, Pattern::plateau, Pattern::leak}) {
        EXPECT_EQ(parse_pattern(pattern_name(pattern)), pattern);
    }
}

TEST(Hog, UnknownPatternIsRejected) { EXPECT_FALSE(parse_pattern("explode").has_value()); }

TEST(Hog, OnlyBurstGrowsInstantly)
{
    EXPECT_EQ(default_grow_time(Pattern::burst), 0);
    EXPECT_GT(default_grow_time(Pattern::ramp), 0);
    EXPECT_GT(default_grow_time(Pattern::leak), default_grow_time(Pattern::ramp));
}
