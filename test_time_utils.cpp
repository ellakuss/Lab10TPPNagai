#include "time_utils.hpp"
#include <gtest/gtest.h>

TEST(TimeUtils, ParsesEpoch) {
    EXPECT_EQ(parseTimestamp("1970-01-01 00:00:00"), 0);
    EXPECT_EQ(parseTimestamp("1970-01-02 00:00:10"), 86410);
}

TEST(TimeUtils, RejectsInvalidText) {
    EXPECT_FALSE(parseTimestamp("garbage").has_value());
    EXPECT_FALSE(parseTimestamp("2026-13-01 00:00:00").has_value());
    EXPECT_FALSE(parseTimestamp("2026-02-30 10:00:00").has_value());
    EXPECT_FALSE(parseTimestamp("2026-11-17 24:00:00").has_value());
    EXPECT_FALSE(parseTimestamp("2026-11-17T10:00:00").has_value());
}

TEST(TimeUtils, MinutesBetween) {
    const auto m = minutesBetween("2026-11-17 08:10:00", "2026-11-17 14:00:00");
    ASSERT_TRUE(m.has_value());
    EXPECT_DOUBLE_EQ(*m, 350.0);
    EXPECT_FALSE(minutesBetween("bad", "2026-11-17 14:00:00").has_value());
}

TEST(TimeUtils, CurrentTimestampHasValidFormat) {
    EXPECT_TRUE(parseTimestamp(currentTimestamp()).has_value());
}
