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

enum class XtCompressMethod : std::uint8_t {
    None = 0,   ///< 无压缩
    Zlib = 1,   ///< zlib/DEFLATE (向后兼容旧服务器)
    Zstd = 2,   ///< Zstandard
    Lz4  = 3,   ///< LZ4
};

enum class XtEncryptMethod : std::uint8_t {
    None = 0,
    Des  = 1,
    Rsa  = 2,
    Aes  = 3,
};

#pragma pack(push, 1)
struct XtPackageHeader {
    std::uint32_t length;       ///< total package size (header + payload)
    std::uint32_t seq;          ///< sequence number
    std::uint16_t cmd;          ///< command id
    std::uint16_t flags;        ///< bit 7-6=version, bit 2-0=compress

    // ── Accessors ──────────────────────────────────────

    /// Version: bits 7-6 of flags (01 = version 1)
    std::uint8_t version() const noexcept {
        return static_cast<std::uint8_t>((flags >> 6) & 0x03);
    }
    void setVersion(std::uint8_t v) noexcept {
        flags = (flags & 0xFF3F) | (static_cast<std::uint16_t>((v & 0x03) << 6));
    }

    /// Compress method: bits 2-0 of flags
    XtCompressMethod compressMethod() const noexcept {
        return static_cast<XtCompressMethod>(flags & 0x07);
    }
    void setCompressMethod(XtCompressMethod m) noexcept {
        flags = (flags & 0xFFF8) | (static_cast<std::uint16_t>(m) & 0x07);
    }

    // ── Serialization (big-endian on wire) ──────────────

    void serialize(void* buf) const {
        std::uint8_t* p = static_cast<std::uint8_t*>(buf);
        // length (4B BE)
        p[0] = static_cast<std::uint8_t>((length >> 24) & 0xFF);
        p[1] = static_cast<std::uint8_t>((length >> 16) & 0xFF);
        p[2] = static_cast<std::uint8_t>((length >> 8) & 0xFF);
        p[3] = static_cast<std::uint8_t>(length & 0xFF);
        // seq (4B BE)
        p[4] = static_cast<std::uint8_t>((seq >> 24) & 0xFF);
        p[5] = static_cast<std::uint8_t>((seq >> 16) & 0xFF);
        p[6] = static_cast<std::uint8_t>((seq >> 8) & 0xFF);
        p[7] = static_cast<std::uint8_t>(seq & 0xFF);
        // cmd (2B BE)
        p[8] = static_cast<std::uint8_t>((cmd >> 8) & 0xFF);
        p[9] = static_cast<std::uint8_t>(cmd & 0xFF);
        // flags (2B BE)
        p[10] = static_cast<std::uint8_t>((flags >> 8) & 0xFF);
        p[11] = static_cast<std::uint8_t>(flags & 0xFF);
    }

    static XtPackageHeader deserialize(const void* buf) {
        XtPackageHeader h{};
        const std::uint8_t* p = static_cast<const std::uint8_t*>(buf);
        h.length = (static_cast<std::uint32_t>(p[0]) << 24)
                 | (static_cast<std::uint32_t>(p[1]) << 16)
                 | (static_cast<std::uint32_t>(p[2]) << 8)
                 | static_cast<std::uint32_t>(p[3]);
        h.seq    = (static_cast<std::uint32_t>(p[4]) << 24)
                 | (static_cast<std::uint32_t>(p[5]) << 16)
                 | (static_cast<std::uint32_t>(p[6]) << 8)
                 | static_cast<std::uint32_t>(p[7]);
        h.cmd    = static_cast<std::uint16_t>(
                     (static_cast<std::uint16_t>(p[8]) << 8)
                   | static_cast<std::uint16_t>(p[9]));
        h.flags  = static_cast<std::uint16_t>(
                     (static_cast<std::uint16_t>(p[10]) << 8)
                   | static_cast<std::uint16_t>(p[11]));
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
