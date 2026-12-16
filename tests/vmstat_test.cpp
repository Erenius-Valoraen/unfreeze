#include "common/vmstat.h"

#include <gtest/gtest.h>

using namespace unfreeze;

TEST(Vmstat, FindsACounter)
{
    std::string_view text = "pgfault 123456\n"
                            "oom_kill 12\n"
                            "oom_kill_extra 99\n";
    EXPECT_EQ(parse_vmstat(text, "oom_kill"), 12U);
    EXPECT_EQ(parse_vmstat(text, "pgfault"), 123456U);
}

TEST(Vmstat, MissingCounterIsZero) { EXPECT_EQ(parse_vmstat("pgfault 1\n", "oom_kill"), 0U); }
