#include "rm/debug/metrics.hpp"

#include <gtest/gtest.h>

#include "rm/debug/exception.hpp"

using namespace rome;
using namespace rome::core;

class MetricsTest : public ::testing::Test {
    protected:
    void SetUp() override {
#ifndef RM_METRICS
        GTEST_SKIP() << "Metrics tests disabled because core was built without RM_METRICS";
#endif
    }
};

TEST_F(MetricsTest, RegisterThread_CurrentThread_OK) {
    Metrics& metrics = Metrics::getInstance();
    if (metrics.isRegistered()) metrics.unregisterThread();

    metrics.registerThread("MetricsTest");

    EXPECT_TRUE(metrics.isRegistered());
    EXPECT_EQ(metrics.getThreadAlias(), "MetricsTest");
    EXPECT_FALSE(metrics.isMemoryTracking());

    metrics.unregisterThread();
    EXPECT_FALSE(metrics.isRegistered());
}

TEST_F(MetricsTest, RegisterAllocation_WhenRegistered_TracksCounters) {
    Metrics& metrics = Metrics::getInstance();
    if (metrics.isRegistered()) metrics.unregisterThread();
    metrics.registerThread("MetricsAllocationTest");

    int value = 0;
    metrics.registerAllocation(&value, 16);

    EXPECT_EQ(metrics.getCurrentBytes(), 16);
    EXPECT_EQ(metrics.getPeakBytes(), 16);
    EXPECT_EQ(metrics.getTotalBytes(), 16);
    EXPECT_EQ(metrics.getTotalAllocations(), 1);
    EXPECT_EQ(metrics.getMissingDeallocations(), 1);

    metrics.registerDeallocation(&value);

    EXPECT_EQ(metrics.getCurrentBytes(), 0);
    EXPECT_EQ(metrics.getPeakBytes(), 16);
    EXPECT_EQ(metrics.getTotalBytes(), 16);
    EXPECT_EQ(metrics.getTotalAllocations(), 1);
    EXPECT_EQ(metrics.getMissingDeallocations(), 0);

    metrics.unregisterThread();
}

TEST_F(MetricsTest, Getters_WhenUnregistered_NoThrow) {
    Metrics& metrics = Metrics::getInstance();
    if (metrics.isRegistered()) metrics.unregisterThread();

    EXPECT_THROW(metrics.getCurrentBytes(), Exception);
    EXPECT_THROW(metrics.getThreadAlias(), Exception);
    EXPECT_THROW(metrics.isMemoryTracking(), Exception);
}
