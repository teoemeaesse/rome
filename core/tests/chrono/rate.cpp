#include "rm/chrono/rate.hpp"

#include <gtest/gtest.h>

using namespace rome::core;

TEST(RateTracker, Constructors_Default_OK) {
    RateTracker tracker(60, 1.0);

    EXPECT_DOUBLE_EQ(tracker.getRate(), 0.0);
}

TEST(RateTracker, Tick_BelowWindow_DoesNotUpdateRate) {
    RateTracker tracker(60, 1.0);

    tracker.tick(0.25);
    tracker.tick(0.25);
    tracker.tick(0.25);

    EXPECT_DOUBLE_EQ(tracker.getRate(), 0.0);
}

TEST(RateTracker, Tick_OverWindow_UpdatesRate) {
    RateTracker tracker(60, 1.0);

    tracker.tick(0.5);
    EXPECT_DOUBLE_EQ(tracker.getRate(), 0.0);

    tracker.tick(0.6);
    EXPECT_GT(tracker.getRate(), 0.0);
}

TEST(RateTracker, Tick_SteadyRate_ReportsRate) {
    for (rome::f64 window : {0.5, 1.0}) {
        for (rome::u32 rate : {30, 60, 120, 144}) {
            RateTracker tracker(rate, window);

            for (rome::u32 i = 0; i < 2 * rate; i++) tracker.tick(1.0 / rate);

            EXPECT_NEAR(tracker.getRate(), rate, 0.001) << "window " << window;
        }
    }
}
