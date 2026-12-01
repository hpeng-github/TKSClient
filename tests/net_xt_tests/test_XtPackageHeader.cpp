/**
 *  test_XtPackageHeader.cpp — unit tests for XtPackageHeader
 */
#include <gtest/gtest.h>
#include "XtPackageHeader.h"

#include <cstring>

using namespace tkn::xt;

TEST(XtPackageHeader, SizeIs12) {
    EXPECT_EQ(sizeof(XtPackageHeader), kXtHeaderLength);
    EXPECT_EQ(kXtHeaderLength, 12u);
}

TEST(XtPackageHeader, SerializeDeserialize) {
    XtPackageHeader header;
    header.length = 0x12345678;
    header.seq   = 0xABCDEF01;
    header.cmd   = 0x0204;
    header.setVersion(1);
    header.setCompressMethod(XtCompressMethod::Zstd);
    header.setEncryptMethod(XtEncryptMethod::Aes);
    header.setStatus(5);

    std::uint8_t buf[12];
    header.serialize(buf);

    XtPackageHeader decoded = XtPackageHeader::deserialize(buf);

    EXPECT_EQ(decoded.length, 0x12345678u);
    EXPECT_EQ(decoded.seq, 0xABCDEF01u);
    EXPECT_EQ(decoded.cmd, 0x0204u);
    EXPECT_EQ(decoded.version(), 1u);
    EXPECT_EQ(decoded.compressMethod(), XtCompressMethod::Zstd);
    EXPECT_EQ(decoded.encryptMethod(), XtEncryptMethod::Aes);
    EXPECT_EQ(decoded.status(), 5u);
}

TEST(XtPackageHeader, VersionField) {
    XtPackageHeader h;
    h.flags = 0;

    h.setVersion(1);
    EXPECT_EQ(h.version(), 1u);

    h.setVersion(15);
    EXPECT_EQ(h.version(), 15u);

    h.setVersion(0);
    EXPECT_EQ(h.version(), 0u);
}

TEST(XtPackageHeader, CompressMethodField) {
    XtPackageHeader h;
    h.flags = 0;

    h.setCompressMethod(XtCompressMethod::None);
    EXPECT_EQ(h.compressMethod(), XtCompressMethod::None);

    h.setCompressMethod(XtCompressMethod::Zlib);
    EXPECT_EQ(h.compressMethod(), XtCompressMethod::Zlib);

    h.setCompressMethod(XtCompressMethod::Zstd);
    EXPECT_EQ(h.compressMethod(), XtCompressMethod::Zstd);

    h.setCompressMethod(XtCompressMethod::Lz4);
    EXPECT_EQ(h.compressMethod(), XtCompressMethod::Lz4);
}

TEST(XtPackageHeader, EncryptMethodField) {
    XtPackageHeader h;
    h.flags = 0;

    h.setEncryptMethod(XtEncryptMethod::None);
    EXPECT_EQ(h.encryptMethod(), XtEncryptMethod::None);

    h.setEncryptMethod(XtEncryptMethod::Des);
    EXPECT_EQ(h.encryptMethod(), XtEncryptMethod::Des);

    h.setEncryptMethod(XtEncryptMethod::Aes);
    EXPECT_EQ(h.encryptMethod(), XtEncryptMethod::Aes);
}

TEST(XtPackageHeader, TotalSize) {
    XtPackageHeader h;
    h.length = 100;
    EXPECT_EQ(h.totalSize(), 112u); // 12 header + 100 payload
}

TEST(XtPackageHeader, WireFormatIsLittleEndian) {
    XtPackageHeader h;
    h.length = 1; // LE: 01 00 00 00
    h.seq = 2;    // LE: 02 00 00 00
    h.cmd = 3;    // LE: 03 00
    h.flags = 0;
    h.statusReserved = 0;

    std::uint8_t buf[12];
    h.serialize(buf);

    EXPECT_EQ(buf[0], 0x01); // length byte 0 (LE)
    EXPECT_EQ(buf[4], 0x02); // seq byte 0 (LE)
    EXPECT_EQ(buf[8], 0x03); // cmd byte 0 (LE)
    EXPECT_EQ(buf[9], 0x00); // cmd byte 1 (LE)
}
