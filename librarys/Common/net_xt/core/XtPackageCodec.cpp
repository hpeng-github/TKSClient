#include "stdafx_3rd.h"
/**
 *  XtPackageCodec.cpp — encode/decode with Zstd, LZ4, Zlib support
 *
 *  Compression priority: Zstd (recommended) > LZ4 (fastest) > Zlib (compat)
 *
 *  @since  2026-11-16
 */
#include "stdafx_3rd.h"
#include "declspec_3rd.hpp"
#include "XtPackageCodec.h"

#ifdef TKN_HAS_ZLIB
#include <zlib.h>
#endif
#ifdef TKN_HAS_ZSTD
#include <zstd.h>
#endif
#ifdef TKN_HAS_LZ4
#include <lz4.h>
#endif

#include <cstring>
#include <algorithm>

namespace tkn::xt {

// ────────────────────────────────────────────────────────
// Constructor / Destructor
// ────────────────────────────────────────────────────────

XtPackageCodec::XtPackageCodec() = default;

XtPackageCodec::~XtPackageCodec()
{
#ifdef TKN_HAS_ZSTD
    // Free zstd dictionaries if loaded
    if (m_zstdCDict) {
        ZSTD_freeCDict(static_cast<ZSTD_CDict*>(m_zstdCDict));
        m_zstdCDict = nullptr;
    }
    if (m_zstdDDict) {
        ZSTD_freeDDict(static_cast<ZSTD_DDict*>(m_zstdDDict));
        m_zstdDDict = nullptr;
    }
    // Free reusable contexts
    if (m_zstdCCtx) {
        ZSTD_freeCCtx(static_cast<ZSTD_CCtx*>(m_zstdCCtx));
        m_zstdCCtx = nullptr;
    }
    if (m_zstdDCtx) {
        ZSTD_freeDCtx(static_cast<ZSTD_DCtx*>(m_zstdDCtx));
        m_zstdDCtx = nullptr;
    }
#endif
}

// ────────────────────────────────────────────────────────
// Dictionary loading
// ────────────────────────────────────────────────────────

bool XtPackageCodec::loadZstdDictionary(ByteSpan dictData)
{
#ifdef TKN_HAS_ZSTD
    if (dictData.empty())
        return false;

    // Free existing dictionaries
    if (m_zstdCDict) {
        ZSTD_freeCDict(static_cast<ZSTD_CDict*>(m_zstdCDict));
        m_zstdCDict = nullptr;
    }
    if (m_zstdDDict) {
        ZSTD_freeDDict(static_cast<ZSTD_DDict*>(m_zstdDDict));
        m_zstdDDict = nullptr;
    }

    m_zstdCDict = ZSTD_createCDict(dictData.data(), dictData.size(), m_zstdLevel);
    m_zstdDDict = ZSTD_createDDict(dictData.data(), dictData.size());

    return (m_zstdCDict != nullptr && m_zstdDDict != nullptr);
#else
    (void)dictData;
    return false;
#endif
}

// ────────────────────────────────────────────────────────
// Compression dispatch
// ────────────────────────────────────────────────────────

ByteVec XtPackageCodec::compress(XtCompressMethod method, ByteSpan data)
{
    switch (method) {
        case XtCompressMethod::Zlib: return compressZlib(data);
        case XtCompressMethod::Zstd: return compressZstd(data);
        case XtCompressMethod::Lz4:  return compressLz4(data);
        default: return ByteVec(data.begin(), data.end());
    }
}

ByteVec XtPackageCodec::decompress(XtCompressMethod method, ByteSpan data)
{
    switch (method) {
        case XtCompressMethod::Zlib: return decompressZlib(data);
        case XtCompressMethod::Zstd: return decompressZstd(data);
        case XtCompressMethod::Lz4:  return decompressLz4(data);
        default: return ByteVec(data.begin(), data.end());
    }
}

// ────────────────────────────────────────────────────────
// Encode (outbound)
// ────────────────────────────────────────────────────────

ByteVec XtPackageCodec::encode(r_uint16 cmd, r_uint32 seq, ByteSpan payload)
{
    if (seq == 0)
        seq = nextSeq();

    // Step 1: Encrypt (if enabled)
    ByteVec processed;
    if (m_encrypt != XtEncryptMethod::None) {
        processed = encrypt(payload);
    } else {
        processed.assign(payload.begin(), payload.end());
    }

    // Step 2: Compress (if enabled)
    if (m_compress != XtCompressMethod::None) {
        processed = compress(m_compress, ByteSpan(processed.data(), processed.size()));
    }

    // Step 3: Build header + payload
    XtPackageHeader header;
    header.length = static_cast<r_uint32>(kXtHeaderLength + processed.size());
    header.seq    = seq;
    header.cmd    = cmd;
    header.flags  = 0;
    header.setVersion(1);
    header.setCompressMethod(m_compress);

    ByteVec result;
    result.resize(kXtHeaderLength + processed.size());

    header.serialize(result.data());
    std::memcpy(result.data() + kXtHeaderLength,
                processed.data(), processed.size());

    return result;
}

// ────────────────────────────────────────────────────────
// Decode (inbound)
// ────────────────────────────────────────────────────────

DecodedMessage XtPackageCodec::decode(const XtPackageHeader& header, ByteSpan payload)
{
    DecodedMessage msg;
    msg.cmd = header.cmd;
    msg.seq = header.seq;

    ByteVec data(payload.begin(), payload.end());

    // Step 1: Decompress (based on header flags — NOT m_compress)
    XtCompressMethod compressMethod = header.compressMethod();
    if (compressMethod != XtCompressMethod::None) {
        data = decompress(compressMethod, ByteSpan(data.data(), data.size()));
    }

    // Step 2: Decrypt (if encryption enabled in codec)
    if (m_encrypt != XtEncryptMethod::None) {
        data = decrypt(ByteSpan(data.data(), data.size()));
    }

    msg.payload = std::move(data);
    return msg;
}

// ────────────────────────────────────────────────────────
// Zlib
// ────────────────────────────────────────────────────────

ByteVec XtPackageCodec::compressZlib(ByteSpan data)
{
#ifdef TKN_HAS_ZLIB
    if (data.empty())
        return {};

    uLong bound = compressBound(static_cast<uLong>(data.size()));
    ByteVec out(bound);

    uLongf outLen = bound;
    r_int32 ret = compress2(
        reinterpret_cast<Bytef*>(out.data()),
        &outLen,
        reinterpret_cast<const Bytef*>(data.data()),
        static_cast<uLong>(data.size()),
        Z_DEFAULT_COMPRESSION);

    if (ret != Z_OK)
        return ByteVec(data.begin(), data.end()); // fallback: uncompressed

    out.resize(outLen);
    return out;
#else
    return ByteVec(data.begin(), data.end());
#endif
}

ByteVec XtPackageCodec::decompressZlib(ByteSpan data)
{
#ifdef TKN_HAS_ZLIB
    if (data.empty())
        return {};

    uLong outLen = static_cast<uLong>(data.size()) * 4;
    if (outLen < 256) outLen = 256;

    ByteVec out;
    r_int32 ret = Z_BUF_ERROR;

    while (ret == Z_BUF_ERROR) {
        out.resize(outLen);
        uLongf actualLen = outLen;
        ret = uncompress(
            reinterpret_cast<Bytef*>(out.data()),
            &actualLen,
            reinterpret_cast<const Bytef*>(data.data()),
            static_cast<uLong>(data.size()));

        if (ret == Z_OK) {
            out.resize(actualLen);
            return out;
        }

        outLen *= 2;
        if (outLen > 64 * 1024 * 1024)
            break;
    }

    return ByteVec(data.begin(), data.end());
#else
    return ByteVec(data.begin(), data.end());
#endif
}

// ────────────────────────────────────────────────────────
// Zstd (recommended)
// ────────────────────────────────────────────────────────

ByteVec XtPackageCodec::compressZstd(ByteSpan data)
{
#ifdef TKN_HAS_ZSTD
    if (data.empty())
        return {};

    size_t bound = ZSTD_compressBound(data.size());
    ByteVec out(bound);

    size_t outLen;

    std::lock_guard<std::mutex> zlk(m_zstdCtxMutex);
    if (m_zstdCDict) {
        // Dictionary mode — optimized for small messages
        if (!m_zstdCCtx)
            m_zstdCCtx = ZSTD_createCCtx();
        outLen = ZSTD_compress_usingCDict(
            static_cast<ZSTD_CCtx*>(m_zstdCCtx),
            out.data(), out.size(),
            data.data(), data.size(),
            static_cast<ZSTD_CDict*>(m_zstdCDict));
    } else {
        // Standard mode
        if (!m_zstdCCtx)
            m_zstdCCtx = ZSTD_createCCtx();
        outLen = ZSTD_compressCCtx(
            static_cast<ZSTD_CCtx*>(m_zstdCCtx),
            out.data(), out.size(),
            data.data(), data.size(),
            m_zstdLevel);
    }

    if (ZSTD_isError(outLen))
        return ByteVec(data.begin(), data.end()); // fallback: uncompressed

    out.resize(outLen);
    return out;
#else
    return ByteVec(data.begin(), data.end());
#endif
}

ByteVec XtPackageCodec::decompressZstd(ByteSpan data)
{
#ifdef TKN_HAS_ZSTD
    if (data.empty())
        return {};

    // Get decompressed size from frame header
    r_uint64 frameContentSize = ZSTD_getFrameContentSize(data.data(), data.size());

    size_t outLen;
    if (frameContentSize != ZSTD_CONTENTSIZE_UNKNOWN &&
        frameContentSize != ZSTD_CONTENTSIZE_ERROR) {
        outLen = static_cast<size_t>(frameContentSize);
    } else {
        // Unknown size — start with 4x and grow
        outLen = data.size() * 4;
        if (outLen < 256) outLen = 256;
    }

    std::lock_guard<std::mutex> zlk(m_zstdCtxMutex);
    if (!m_zstdDCtx)
        m_zstdDCtx = ZSTD_createDCtx();

    while (true) {
        ByteVec out(outLen);

        size_t ret;
        if (m_zstdDDict) {
            // Dictionary mode
            ret = ZSTD_decompress_usingDDict(
                static_cast<ZSTD_DCtx*>(m_zstdDCtx),
                out.data(), out.size(),
                data.data(), data.size(),
                static_cast<ZSTD_DDict*>(m_zstdDDict));
        } else {
            ret = ZSTD_decompressDCtx(
                static_cast<ZSTD_DCtx*>(m_zstdDCtx),
                out.data(), out.size(),
                data.data(), data.size());
        }

        if (!ZSTD_isError(ret)) {
            out.resize(ret);
            return out;
        }

        // If we know the content size and buffer is already large enough,
        // it's data corruption — don't retry with larger buffer
        if (frameContentSize != ZSTD_CONTENTSIZE_UNKNOWN &&
            frameContentSize != ZSTD_CONTENTSIZE_ERROR &&
            outLen >= static_cast<size_t>(frameContentSize))
            break;

        // Grow buffer and retry
        outLen *= 2;
        if (outLen > 64 * 1024 * 1024)
            break;
    }

    return ByteVec(data.begin(), data.end());
#else
    return ByteVec(data.begin(), data.end());
#endif
}

// ────────────────────────────────────────────────────────
// LZ4 (ultra-fast)
// ────────────────────────────────────────────────────────

ByteVec XtPackageCodec::compressLz4(ByteSpan data)
{
#ifdef TKN_HAS_LZ4
    if (data.empty())
        return {};

    r_int32 nBound = LZ4_compressBound(static_cast<r_int32>(data.size()));
    ByteVec out(nBound);

    // LZ4_compress_default returns compressed size, or 0 on failure
    r_int32 outLen = LZ4_compress_default(
        reinterpret_cast<const char*>(data.data()),
        reinterpret_cast<char*>(out.data()),
        static_cast<r_int32>(data.size()),
        nBound);

    if (outLen <= 0)
        return ByteVec(data.begin(), data.end()); // fallback: uncompressed

    out.resize(outLen);
    return out;
#else
    return ByteVec(data.begin(), data.end());
#endif
}

ByteVec XtPackageCodec::decompressLz4(ByteSpan data)
{
#ifdef TKN_HAS_LZ4
    if (data.empty())
        return {};

    // LZ4 doesn't store original size in the frame — we need to guess.
    // Strategy: try increasingly larger buffers.
    r_int32 outLen = static_cast<r_int32>(data.size()) * 4;
    if (outLen < 256) outLen = 256;

    ByteVec out;

    while (true) {
        out.resize(outLen);

        // LZ4_decompress_safe returns decompressed size, or negative on error
        r_int32 ret = LZ4_decompress_safe(
            reinterpret_cast<const char*>(data.data()),
            reinterpret_cast<char*>(out.data()),
            static_cast<r_int32>(data.size()),
            outLen);

        if (ret >= 0) {
            out.resize(ret);
            return out;
        }

        // Buffer too small — grow
        outLen *= 2;
        if (outLen > 64 * 1024 * 1024)
            break;
    }

    return ByteVec(data.begin(), data.end());
#else
    return ByteVec(data.begin(), data.end());
#endif
}

// ────────────────────────────────────────────────────────
// Encryption (stubs)
// ────────────────────────────────────────────────────────

ByteVec XtPackageCodec::encrypt(ByteSpan data)
{
    // TODO: Plug in actual AES-GCM implementation (recommended)
    // For now, pass through
    return ByteVec(data.begin(), data.end());
}

ByteVec XtPackageCodec::decrypt(ByteSpan data)
{
    // TODO: Plug in actual AES-GCM implementation (recommended)
    // For now, pass through
    return ByteVec(data.begin(), data.end());
}

} // namespace tkn::xt
