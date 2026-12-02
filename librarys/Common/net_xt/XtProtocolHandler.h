/**
 *  XtProtocolHandler.h — Xt protocol handler implementing IProtocolHandler
 *
 *  Bridges raw TCP bytes ↔ decoded Xt messages using
 *  XtPackageFramer + XtPackageCodec.
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_XT_XTPROTOCOLHANDLER_H__
#define __TKN_NET_XT_XTPROTOCOLHANDLER_H__

#include "NetCommon.h"
#include "IProtocolHandler.h"
#include "XtPackageFramer.h"
#include "XtPackageCodec.h"

#include <memory>

namespace tkn::xt {

class DLL_TRANS_NET_XT XtProtocolHandler : public tkn::IProtocolHandler {
public:
    XtProtocolHandler();
    ~XtProtocolHandler() override = default;

    // ── IProtocolHandler ──────────────────────────────────

    void onRawData(ByteSpan data) override;
    std::optional<DecodedMessage> nextMessage() override;
    ByteVec encode(const OutboundMessage& msg) override;
    bool onSessionReady(TcpSessionPtr session) override;
    void onSessionClosing(TcpSessionPtr session) override;
    std::size_t maxPackageSize() const override { return 64 * 1024 * 1024; }

    // ── Xt-specific accessors ─────────────────────────────

    XtPackageCodec& codec() { return m_codec; }
    const XtPackageCodec& codec() const { return m_codec; }

    void setCompress(XtCompressMethod method) { m_codec.setCompress(method); }
    void setEncrypt(XtEncryptMethod method) { m_codec.setEncrypt(method); }

    /// Set zstd compression level (1=fast .. 22=max, default=3)
    void setZstdLevel(r_int32 level) { m_codec.setZstdLevel(level); }

    /// Load a pre-trained zstd dictionary for small message compression
    /// Train with ZDICT_trainFromBuffer() on sample quote data
    bool loadZstdDictionary(ByteSpan dictData) { return m_codec.loadZstdDictionary(dictData); }
    bool hasZstdDictionary() const { return m_codec.hasZstdDictionary(); }

private:
    XtPackageFramer m_framer;
    XtPackageCodec  m_codec;
};

} // namespace tkn::xt

#endif // __TKN_NET_XT_XTPROTOCOLHANDLER_H__
