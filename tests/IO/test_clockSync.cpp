#include "ClockSync.h"

#include <gtest/gtest.h>

TEST(ClockSyncTest, VerifyEstimateOffset)
{
    std::vector<rs::ScanEvent> events;

    const std::int64_t trueOffset = 5000000000;
    const std::int64_t tolerance = 200000;

    for (int i = 1; i <= 20; ++i)
    {
        rs::ScanEvent e;

        e.sequence = i;
        e.deviceTimestampUs = i * 1000000;

        // Delay between 0.1 and 5 ms.
        const std::int64_t delayNs = 100000 + ((i-1) * 200000);

        e.hostReceiptTimestampNs = rs::io::ClockSync::deviceToHostNs(e.deviceTimestampUs, 
            trueOffset) + delayNs;
        e.type = "HEARTBEAT";

        events.push_back(e);
    }

    auto estimate = rs::io::ClockSync::estimateOffset(events);
    ASSERT_TRUE(estimate.has_value());

    const std::int64_t error = std::abs(*estimate - trueOffset);
    EXPECT_LT(error, tolerance);
}
