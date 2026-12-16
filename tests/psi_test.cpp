#include "common/psi.h"

#include <gtest/gtest.h>

using namespace unfreeze;

TEST(Psi, ReadsTotalsInMicrosecondsAsNanos)
{
    auto stall = parse_stall("some avg10=0.00 avg60=1.01 avg300=31.55 total=1069268240\n"
                             "full avg10=0.00 avg60=0.80 avg300=25.11 total=877503921\n");
    EXPECT_EQ(stall.some, 1069268240LL * 1000);
    EXPECT_EQ(stall.full, 877503921LL * 1000);
}

TEST(Psi, CpuFileWithoutFullLine)
{
    // Kernels before 5.13 have no "full" line in /proc/pressure/cpu.
    auto stall = parse_stall("some avg10=1.14 avg60=1.80 avg300=25.07 total=1439102182\n");
    EXPECT_EQ(stall.some, 1439102182LL * 1000);
    EXPECT_EQ(stall.full, 0);
}

TEST(Psi, DifferenceBetweenTwoReadings)
{
    Pressure start{.cpu = {10, 0}, .memory = {100, 50}, .io = {7, 3}};
    Pressure end{.cpu = {15, 0}, .memory = {400, 80}, .io = {7, 3}};
    auto during = end - start;
    EXPECT_EQ(during.cpu.some, 5);
    EXPECT_EQ(during.memory.some, 300);
    EXPECT_EQ(during.memory.full, 30);
    EXPECT_EQ(during.io.some, 0);
}
