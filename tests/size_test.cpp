#include "common/size.h"

#include <gtest/gtest.h>

#include <stdexcept>

using namespace unfreeze;

TEST(Size, ParsesSuffixes)
{
    EXPECT_EQ(parse_size("100"), 100U);
    EXPECT_EQ(parse_size("4K"), 4096U);
    EXPECT_EQ(parse_size("512M"), 512ULL << 20);
    EXPECT_EQ(parse_size("4G"), 4ULL << 30);
}

TEST(Size, RejectsNonsense)
{
    EXPECT_THROW(parse_size("lots"), std::invalid_argument);
    EXPECT_THROW(parse_size("4X"), std::invalid_argument);
    EXPECT_THROW(parse_size(""), std::invalid_argument);
}

TEST(Size, FormatsForPeople)
{
    EXPECT_EQ(format_size(512), "512 B");
    EXPECT_EQ(format_size(1536ULL << 20), "1.5 GiB");
}
