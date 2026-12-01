/**
 *  XtPackageCodec.h — Xt protocol encode/decode (compress + encrypt + header)
 *
 *  Compression support:
 *    - Zstd (recommended): level 1-22, dictionary mode for small messages
 *    - LZ4 (ultra-fast): for low-latency trading
 *    - Zlib (compat): backward compatible with old servers
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_XT_XTPACKAGECODEC_H__
#define __TKN_NET_XT_XTPACKAGECODEC_H__

#include "NetCommon.h"
#include "NetDefs.h"
#include "XtPackageHeader.h"
#include "DecodedMessage.h"

#include <cstdint>

namespace tkn::xt {

class DLL_TRANS_NET_XT XtPackageCodec {
public:
    XtPackageCodec();
    ~XtPackageCodec();

    /// Set compression method for outbound packages
    void setCompress(XtCompressMethod method) { m_compress = method; }

    /// Get current compression method
    XtCompressMethod compress() const { return m_compress; }

    /// Set encryption method for outbound packages
    void setEncrypt(XtEncryptMethod method) { m_encrypt = method; }

    /// Set zstd compression level (1=fast .. 22=max, default=3)
    /// Only affects Zstd compression; ignored for other methods
    void setZstdLevel(int level) { m_zstdLevel = level; }

    /// Load a pre-trained zstd dictionary for small message compression
    /// @param dictData Dictionary bytes (trained via ZDICT_trainFromBuffer)
    /// @return true if loaded successfully
    bool loadZstdDictionary(ByteSpan dictData);

    /// Check if a zstd dictionary is loaded
    bool hasZstdDictionary() const { return m_zstdCDict != nullptr; }

    /// Set sequence number seed (for outbound)
    void setSeqStart(std::uint32_t start) { m_nextSeq = start; }

    /// Generate next sequence number
    std::uint32_t nextSeq() { return m_nextSeq++; }

    // ── Encode (outbound) ─────────────────────────────────

    /// Encode a message to wire bytes (header + compressed/encrypted payload)
    /// @param cmd Command ID
    /// @param seq Sequence number (0 = automatically generated)
    /// @param payload Raw payload bytes
    ByteVec encode(std::uint16_t cmd, std::uint32_t seq, ByteSpan payload);

    /// Convenience: encode from OutboundMessage
    ByteVec encode(const OutboundMessage& msg) {
        return encode(msg.cmd, msg.seq, msg.payload);
    }

    // ── Decode (inbound) ──────────────────────────────────

    /// Decode a raw frame (from XtPackageFramer) to DecodedMessage
    /// Handles decompression + decryption based on header flags
    DecodedMessage decode(const XtPackageHeader& header, ByteSpan payload);

private:
    // Compression dispatch
    ByteVec compress(XtCompressMethod method, ByteSpan data);
    ByteVec decompress(XtCompressMethod method, ByteSpan data);

    // Zlib
    ByteVec compressZlib(ByteSpan data);
    ByteVec decompressZlib(ByteSpan data);

    // Zstd
    ByteVec compressZstd(ByteSpan data);
    ByteVec decompressZstd(ByteSpan data);

    // LZ4
    ByteVec compressLz4(ByteSpan data);
    ByteVec decompressLz4(ByteSpan data);

    // Encryption (stub — actual DES/RSA/AES implementation to be plugged in)
    ByteVec encrypt(ByteSpan data);
    ByteVec decrypt(ByteSpan data);

    XtCompressMethod m_compress{XtCompressMethod::None};
    XtEncryptMethod  m_encrypt{XtEncryptMethod::None};
    std::uint32_t    m_nextSeq{1};
    int              m_zstdLevel{3};

    // Zstd dictionary (opaque pointer to ZSTD_CDict / ZSTD_DDict)
    // Stored as void* to avoid pulling zstd.h into the header
    void*             m_zstdCDict{nullptr};  ///< compression dictionary
    void*             m_zstdDDict{nullptr};  ///< decompression dictionary
};

} // namespace tkn::xt

#endif // __TKN_NET_XT_XTPACKAGECODEC_H__
