/**
 *  XtPackageHeader.h — Xt protocol 12-byte package header (big-endian)
 *
 *  Wire format (all fields big-endian, compatible with XtServer):
 *    [0..3]  length   (uint32 BE) — total package size (header + payload)
 *    [4..7]  seq      (uint32 BE) — sequence number
 *    [8..9]  cmd      (uint16 BE) — command id (3 = BSON RPC)
 *    [10..11] flags   (uint16 BE) — bit 7-6=version, bit 2-0=compress
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_XT_XTPACKAGEHEADER_H__
#define __TKN_NET_XT_XTPACKAGEHEADER_H__

#include "NetDefs.h"

#include <cstdint>
#include <cstring>

namespace tkn::xt {

static constexpr std::size_t kXtHeaderLength = 12;

enum class XtCompressMethod : r_uint8 {
    None = 0,   ///< 无压缩
    Zlib = 1,   ///< zlib/DEFLATE (向后兼容旧服务器)
    Zstd = 2,   ///< Zstandard
    Lz4  = 3,   ///< LZ4
};

enum class XtEncryptMethod : r_uint8 {
    None = 0,
    Des  = 1,
    Rsa  = 2,
    Aes  = 3,
};

#pragma pack(push, 1)
struct XtPackageHeader {
    r_uint32 length;       ///< total package size (header + payload)
    r_uint32 seq;          ///< sequence number
    r_uint16 cmd;          ///< command id
    r_uint16 flags;        ///< bit 7-6=version, bit 2-0=compress

    // ── Accessors ──────────────────────────────────────

    /// Version: bits 7-6 of flags (01 = version 1)
    r_uint8 version() const noexcept {
        return static_cast<r_uint8>((flags >> 6) & 0x03);
    }
    void setVersion(r_uint8 v) noexcept {
        flags = (flags & 0xFF3F) | (static_cast<r_uint16>((v & 0x03) << 6));
    }

    /// Compress method: bits 2-0 of flags
    XtCompressMethod compressMethod() const noexcept {
        return static_cast<XtCompressMethod>(flags & 0x07);
    }
    void setCompressMethod(XtCompressMethod m) noexcept {
        flags = (flags & 0xFFF8) | (static_cast<r_uint16>(m) & 0x07);
    }

    // ── Serialization (big-endian on wire) ──────────────

    void serialize(void* buf) const {
        r_uint8* p = static_cast<r_uint8*>(buf);
        // length (4B BE)
        p[0] = static_cast<r_uint8>((length >> 24) & 0xFF);
        p[1] = static_cast<r_uint8>((length >> 16) & 0xFF);
        p[2] = static_cast<r_uint8>((length >> 8) & 0xFF);
        p[3] = static_cast<r_uint8>(length & 0xFF);
        // seq (4B BE)
        p[4] = static_cast<r_uint8>((seq >> 24) & 0xFF);
        p[5] = static_cast<r_uint8>((seq >> 16) & 0xFF);
        p[6] = static_cast<r_uint8>((seq >> 8) & 0xFF);
        p[7] = static_cast<r_uint8>(seq & 0xFF);
        // cmd (2B BE)
        p[8] = static_cast<r_uint8>((cmd >> 8) & 0xFF);
        p[9] = static_cast<r_uint8>(cmd & 0xFF);
        // flags (2B BE)
        p[10] = static_cast<r_uint8>((flags >> 8) & 0xFF);
        p[11] = static_cast<r_uint8>(flags & 0xFF);
    }

    static XtPackageHeader deserialize(const void* buf) {
        XtPackageHeader h{};
        const r_uint8* p = static_cast<const r_uint8*>(buf);
        h.length = (static_cast<r_uint32>(p[0]) << 24)
                 | (static_cast<r_uint32>(p[1]) << 16)
                 | (static_cast<r_uint32>(p[2]) << 8)
                 | static_cast<r_uint32>(p[3]);
        h.seq    = (static_cast<r_uint32>(p[4]) << 24)
                 | (static_cast<r_uint32>(p[5]) << 16)
                 | (static_cast<r_uint32>(p[6]) << 8)
                 | static_cast<r_uint32>(p[7]);
        h.cmd    = static_cast<r_uint16>(
                     (static_cast<r_uint16>(p[8]) << 8)
                   | static_cast<r_uint16>(p[9]));
        h.flags  = static_cast<r_uint16>(
                     (static_cast<r_uint16>(p[10]) << 8)
                   | static_cast<r_uint16>(p[11]));
        return h;
    }

    /// Total package size on wire (== length field)
    std::size_t totalSize() const noexcept {
        return length;
    }

    /// Payload size (length - header)
    std::size_t payloadSize() const noexcept {
        return (length >= kXtHeaderLength) ? (length - kXtHeaderLength) : 0;
    }
};
#pragma pack(pop)

static_assert(sizeof(XtPackageHeader) == kXtHeaderLength,
    "XtPackageHeader must be 12 bytes");

} // namespace tkn::xt

#endif // __TKN_NET_XT_XTPACKAGEHEADER_H__
