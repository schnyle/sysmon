#include <cstdlib>

#include <gtest/gtest.h>

TEST(Smoke, BinaryStartsAndExitsCleanly)
{
  // NOLINTNEXTLINE(bugprone-command-processor): fixed path set by CMake
  EXPECT_EQ(std::system(SYSMON_PATH), 0);
}
