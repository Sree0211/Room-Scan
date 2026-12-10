#include "SerialProtocol.h"

#include <gtest/gtest.h>


TEST(SerialProtocolParser, validEventCheck)
{
    rs::io::SerialProtocolParser p;
    const auto msgs = p.feed("V1,1,1000,BUTTON_PRESSED,1\n");

    ASSERT_EQ(msgs.size(), 1);
    EXPECT_EQ(msgs[0].type, rs::io::ProtocolMessageType::Event);
    EXPECT_EQ(msgs[0].sequence, 1);
    EXPECT_EQ(msgs[0].deviceTimestampUs, 1000);
    EXPECT_EQ(msgs[0].eventType, "BUTTON_PRESSED");
    EXPECT_EQ(msgs[0].value, 1);
}

TEST(SerialProtocolParser, deviceBannerCheck)
{
    rs::io::SerialProtocolParser p;
    const auto msgs = p.feed("ROOMSCAN,1,ESP32-S3,0.1.0\n");

    ASSERT_EQ(msgs.size(), 1);

    EXPECT_EQ(msgs[0].type, rs::io::ProtocolMessageType::DeviceInfo);
    EXPECT_EQ(msgs[0].protocolVersion, 1);
    EXPECT_EQ(msgs[0].deviceType, "ESP32-S3");
    EXPECT_EQ(msgs[0].firmwareVersion, "0.1.0");
}

TEST(SerialProtocolParser, lineSplitAcrossReadsCheck)
{
    rs::io::SerialProtocolParser p;
    const auto first = p.feed("V1,1,1000,BUTTON_");

    EXPECT_TRUE(first.empty());

    const auto second = p.feed("PRESSED,1\n");

    EXPECT_EQ(second[0].type, rs::io::ProtocolMessageType::Event);
    EXPECT_EQ(second[0].eventType, "BUTTON_PRESSED");
}

TEST(SerialProtocolParser, garbageFeedCheck)
{
    rs::io::SerialProtocolParser p;
    const auto msgs = p.feed("hello welcome\n");
    const auto stats = p.statistics();

    EXPECT_TRUE(msgs.empty());
    EXPECT_EQ(stats.invalidMessages, 1);
}

TEST(SerialProtocolParser, multipleLinesOneReadCheck)
{
    rs::io::SerialProtocolParser p;
    const auto msgs = p.feed(
        "V1,1,1000,BUTTON_PRESSED,1\n"
        "V1,2,2000,BUTTON_RELEASED,0\n"
        "V1,3,1000,RANDOM_CHECK,0\n"
    );

    ASSERT_EQ(msgs.size(), 3);
    
    EXPECT_EQ(msgs[0].sequence, 1);
    EXPECT_EQ(msgs[1].sequence, 2);
}