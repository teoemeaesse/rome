#include "rm/platform/platform.hpp"

#include <gtest/gtest.h>

using namespace rome;
using namespace rome::core;

TEST(Platform, GetName_Always_ReturnsPlatformName) { EXPECT_STREQ(Platform::getName(), PLATFORM_NAME); }

TEST(Platform, Time_Always_IsMonotonic) {
    f64 first = Platform::time();
    f64 second = Platform::time();

    EXPECT_GE(second, first);
}

TEST(Platform, TimeNS_Always_IsMonotonic) {
    u64 first = Platform::timeNS();
    u64 second = Platform::timeNS();

    EXPECT_GE(second, first);
}

TEST(Platform, Endianness_Always_IsExclusive) { EXPECT_NE(Platform::isLittleEndian(), Platform::isBigEndian()); }

TEST(Platform, SwapEndian_Always_ReversesBytes) {
    u32 value = 0x11223344;

    Platform::swapEndian(&value, sizeof(value));

    EXPECT_EQ(value, 0x44332211);
}

TEST(Platform, MacOS_Always_LittleEndian) {
    if (Platform::isMacOS()) EXPECT_TRUE(Platform::isLittleEndian());
}

TEST(Platform, Windows_Always_LittleEndian) {
    if (Platform::isWindows()) EXPECT_TRUE(Platform::isLittleEndian());
}
