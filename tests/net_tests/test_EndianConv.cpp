/**
 *  test_EndianConv.cpp — unit tests for EndianConv
 */
#include <gtest/gtest.h>
#include "EndianConv.h"

using namespace tkn;

TEST(EndianConv, HostToNet16) {
    EXPECT_EQ(hostToNet16(0x1234), 0x3412);
    EXPECT_EQ(hostToNet16(0x0000), 0x0000);
    EXPECT_EQ(hostToNet16(0xFFFF), 0xFFFF);
}

TEST(EndianConv, HostToNet32) {
    EXPECT_EQ(hostToNet32(0x12345678), 0x78563412);
    EXPECT_EQ(hostToNet32(0x00000000), 0x00000000);
    EXPECT_EQ(hostToNet32(0xFFFFFFFF), 0xFFFFFFFF);
}

TEST(EndianConv, NetToHostIsInverse) {
    std::uint16_t v16 = 0xABCD;
    EXPECT_EQ(netToHost16(hostToNet16(v16)), v16);

    std::uint32_t v32 = 0x12345678;
    EXPECT_EQ(netToHost32(hostToNet32(v32)), v32);
}

TEST(EndianConv, ReadWriteLE16) {
    std::uint8_t buf[2];
    writeLE16(buf, 0x1234);
    EXPECT_EQ(buf[0], 0x34);
    EXPECT_EQ(buf[1], 0x12);
    EXPECT_EQ(readLE16(buf), 0x1234);
}

TEST(EndianConv, ReadWriteLE32) {
    std::uint8_t buf[4];
    writeLE32(buf, 0x12345678);
    EXPECT_EQ(buf[0], 0x78);
    EXPECT_EQ(buf[1], 0x56);
    EXPECT_EQ(buf[2], 0x34);
    EXPECT_EQ(buf[3], 0x12);
    EXPECT_EQ(readLE32(buf), 0x12345678);
}
