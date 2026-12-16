#include "common/meminfo.h"

#include <gtest/gtest.h>

using namespace unfreeze;

TEST(MemInfo, ReadsTheFieldsWeNeed)
{
    auto info = parse_meminfo("MemTotal:       16043044 kB\n"
                              "MemFree:         4413304 kB\n"
                              "MemAvailable:    7498380 kB\n"
                              "SwapTotal:       8388604 kB\n");
    EXPECT_EQ(info.total, 16043044ULL * 1024);
    EXPECT_EQ(info.available, 7498380ULL * 1024);
    EXPECT_EQ(info.swap_total, 8388604ULL * 1024);
}

TEST(MemInfo, MissingFieldsStayZero)
{
    auto info = parse_meminfo("MemTotal: 1024 kB\n");
    EXPECT_EQ(info.total, 1024ULL * 1024);
    EXPECT_EQ(info.available, 0U);
}
