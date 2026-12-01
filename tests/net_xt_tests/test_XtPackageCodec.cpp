/**
 *  test_XtPackageCodec.cpp — unit tests for XtPackageCodec
 */
#include <gtest/gtest.h>
#include "XtPackageCodec.h"
#include "XtPackageFramer.h"

using namespace tkn::xt;

TEST(XtPackageCodec, EncodeNoCompression) {
    XtPackageCodec codec;
    codec.setCompress(XtCompressMethod::None);

    std::byte payload[] = {std::byte{0x01}, std::byte{0x02}, std::byte{0x03}};
    ByteVec encoded = codec.encode(0x0100, 1, ByteSpan(payload, 3));

    // Encoded = 12-byte header + payload
    EXPECT_EQ(encoded.size(), kXtHeaderLength + 3);

    // Verify header
    XtPackageHeader header = XtPackageHeader::deserialize(encoded.data());
    EXPECT_EQ(header.cmd, 0x0100u);
    EXPECT_EQ(header.seq, 1u);
    EXPECT_EQ(header.length, 3u);
    EXPECT_EQ(header.compressMethod(), XtCompressMethod::None);
}

TEST(XtPackageCodec, EncodeDecodeRoundtrip) {
    XtPackageCodec codec;
    codec.setCompress(XtCompressMethod::None);

    std::string payloadStr = "Hello, Xt Protocol!";
    ByteSpan payload = tkn::toByteSpan(payloadStr);

    ByteVec encoded = codec.encode(0x0001, 100, payload);

    // Parse with framer
    XtPackageFramer framer;
    framer.feed(ByteSpan(encoded.data(), encoded.size()));

    std::optional<XtRawFrame> frame = framer.nextFrame();
    ASSERT_TRUE(frame.has_value());

    // Decode
    DecodedMessage msg = codec.decode(frame->header, frame->payload);

    EXPECT_EQ(msg.cmd, 0x0001u);
    EXPECT_EQ(msg.seq, 100u);
    EXPECT_EQ(msg.payload.size(), payloadStr.size());

    // Verify payload content
    std::string decoded(msg.payload.begin(), msg.payload.end());
    EXPECT_EQ(decoded, payloadStr);
}

TEST(XtPackageCodec, AutoSeqGeneration) {
    XtPackageCodec codec;
    codec.setCompress(XtCompressMethod::None);

    std::byte payload[] = {std::byte{1}};
    ByteVec e1 = codec.encode(0x0001, 0, ByteSpan(payload, 1)); // seq=0 → auto
    ByteVec e2 = codec.encode(0x0001, 0, ByteSpan(payload, 1)); // seq=0 → auto

    XtPackageHeader h1 = XtPackageHeader::deserialize(e1.data());
    XtPackageHeader h2 = XtPackageHeader::deserialize(e2.data());

    EXPECT_NE(h1.seq, h2.seq);
    EXPECT_EQ(h2.seq, h1.seq + 1);
}

TEST(XtPackageCodec, ZlibCompressionRoundtrip) {
    XtPackageCodec codec;
    codec.setCompress(XtCompressMethod::Zlib);

    // Create repetitive data that compresses well
    std::string payloadStr(100, 'X');
    ByteSpan payload = tkn::toByteSpan(payloadStr);

    ByteVec encoded = codec.encode(0x0010, 1, payload);

    // Verify header has compress flag set
    XtPackageHeader header = XtPackageHeader::deserialize(encoded.data());
    EXPECT_EQ(header.compressMethod(), XtCompressMethod::Zlib);

    // Compressed data should be smaller than original (for repetitive data)
    EXPECT_LT(header.length, payloadStr.size());

    // Decode and verify
    DecodedMessage msg = codec.decode(header,
        ByteSpan(encoded.data() + kXtHeaderLength, header.length));

    EXPECT_EQ(msg.payload.size(), payloadStr.size());
    std::string decoded(msg.payload.begin(), msg.payload.end());
    EXPECT_EQ(decoded, payloadStr);
}

TEST(XtPackageCodec, SetZstdLevel) {
    XtPackageCodec codec;
    codec.setZstdLevel(19); // Max compression level
    // Just verify it doesn't crash
    EXPECT_NO_THROW({
        codec.setZstdLevel(1);
        codec.setZstdLevel(22);
    });
}

TEST(XtPackageCodec, EmptyPayload) {
    XtPackageCodec codec;
    codec.setCompress(XtCompressMethod::None);

    ByteVec encoded = codec.encode(0x0001, 1, ByteSpan());

    EXPECT_EQ(encoded.size(), kXtHeaderLength);

    XtPackageHeader header = XtPackageHeader::deserialize(encoded.data());
    EXPECT_EQ(header.length, 0u);
}
