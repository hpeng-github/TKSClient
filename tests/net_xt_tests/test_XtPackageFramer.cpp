/**
 *  test_XtPackageFramer.cpp — unit tests for XtPackageFramer
 */
#include <gtest/gtest.h>
#include "XtPackageFramer.h"

using namespace tkn::xt;

namespace {

/// Build a complete wire package from header fields + payload
ByteVec buildPackage(std::uint16_t cmd, std::uint32_t seq, ByteSpan payload) {
    XtPackageHeader header;
    header.length = static_cast<std::uint32_t>(payload.size());
    header.seq   = seq;
    header.cmd   = cmd;
    header.flags = 0;
    header.statusReserved = 0;

    ByteVec result(kXtHeaderLength + payload.size());
    header.serialize(result.data());
    std::memcpy(result.data() + kXtHeaderLength, payload.data(), payload.size());
    return result;
}

} // anonymous namespace

TEST(XtPackageFramer, EmptyBuffer) {
    XtPackageFramer framer;
    EXPECT_FALSE(framer.nextFrame().has_value());
    EXPECT_EQ(framer.bufferedBytes(), 0u);
}

TEST(XtPackageFramer, SingleCompletePackage) {
    std::byte payload[] = {std::byte{0x41}, std::byte{0x42}, std::byte{0x43}};
    ByteVec pkg = buildPackage(0x0100, 1, ByteSpan(payload, 3));

    XtPackageFramer framer;
    framer.feed(ByteSpan(pkg.data(), pkg.size()));

    std::optional<XtRawFrame> frame = framer.nextFrame();
    ASSERT_TRUE(frame.has_value());
    EXPECT_EQ(frame->header.cmd, 0x0100u);
    EXPECT_EQ(frame->header.seq, 1u);
    EXPECT_EQ(frame->header.length, 3u);
    EXPECT_EQ(frame->payload.size(), 3u);
    EXPECT_EQ(frame->payload[0], std::byte{0x41});

    // No more frames
    EXPECT_FALSE(framer.nextFrame().has_value());
}

TEST(XtPackageFramer, PartialThenComplete) {
    std::byte payload[] = {std::byte{1}, std::byte{2}, std::byte{3}, std::byte{4}, std::byte{5}};
    ByteVec pkg = buildPackage(0x0002, 42, ByteSpan(payload, 5));

    XtPackageFramer framer;

    // Feed first 8 bytes (partial — less than header)
    framer.feed(ByteSpan(pkg.data(), 8));
    EXPECT_FALSE(framer.nextFrame().has_value());

    // Feed remaining bytes
    framer.feed(ByteSpan(pkg.data() + 8, pkg.size() - 8));

    std::optional<XtRawFrame> frame = framer.nextFrame();
    ASSERT_TRUE(frame.has_value());
    EXPECT_EQ(frame->header.seq, 42u);
    EXPECT_EQ(frame->payload.size(), 5u);
}

TEST(XtPackageFramer, MultiplePackagesInOneFeed) {
    std::byte p1[] = {std::byte{0xAA}};
    std::byte p2[] = {std::byte{0xBB}, std::byte{0xCC}};

    ByteVec pkg1 = buildPackage(0x0010, 1, ByteSpan(p1, 1));
    ByteVec pkg2 = buildPackage(0x0020, 2, ByteSpan(p2, 2));

    // Concatenate both packages
    ByteVec combined;
    combined.insert(combined.end(), pkg1.begin(), pkg1.end());
    combined.insert(combined.end(), pkg2.begin(), pkg2.end());

    XtPackageFramer framer;
    framer.feed(ByteSpan(combined.data(), combined.size()));

    std::optional<XtRawFrame> f1 = framer.nextFrame();
    ASSERT_TRUE(f1.has_value());
    EXPECT_EQ(f1->header.cmd, 0x0010u);
    EXPECT_EQ(f1->payload.size(), 1u);

    std::optional<XtRawFrame> f2 = framer.nextFrame();
    ASSERT_TRUE(f2.has_value());
    EXPECT_EQ(f2->header.cmd, 0x0020u);
    EXPECT_EQ(f2->payload.size(), 2u);

    EXPECT_FALSE(framer.nextFrame().has_value());
}

TEST(XtPackageFramer, Reset) {
    std::byte payload[] = {std::byte{1}};
    ByteVec pkg = buildPackage(0x0001, 1, ByteSpan(payload, 1));

    XtPackageFramer framer;
    framer.feed(ByteSpan(pkg.data(), pkg.size()));
    framer.reset();

    EXPECT_EQ(framer.bufferedBytes(), 0u);
    EXPECT_FALSE(framer.nextFrame().has_value());
}

TEST(XtPackageFramer, InvalidLengthResets) {
    // Create a header with an absurdly large length (> 64MB limit)
    std::uint8_t badBuf[12] = {};
    badBuf[0] = 0x01; badBuf[1] = 0x00; badBuf[2] = 0x00; badBuf[3] = 0x80; // length = 0x80000001 > 64MB

    XtPackageFramer framer;
    framer.feed(ByteSpan(reinterpret_cast<const std::byte*>(badBuf), 12));

    // Should return nullopt and reset
    EXPECT_FALSE(framer.nextFrame().has_value());
    EXPECT_EQ(framer.bufferedBytes(), 0u);
}
