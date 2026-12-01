/**
 *  IProtocolHandler.h — vendor-specific protocol handler interface
 *
 *  Vendor extensions implement this to provide framing + encoding/decoding.
 *  The generic TcpSession calls onRawData() → nextMessage() for inbound,
 *  and encode() for outbound.
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_IPROTOCOLHANDLER_H__
#define __TKN_NET_IPROTOCOLHANDLER_H__

#include "platform/NetCommon.h"
#include "core/NetDefs.h"
#include "protocol/DecodedMessage.h"

#include <optional>
#include <memory>
#include <functional>

namespace tkn {

// Forward
class TcpSession;
using TcpSessionPtr = std::shared_ptr<TcpSession>;

class DLL_TRANS_NET IProtocolHandler {
public:
    virtual ~IProtocolHandler() = default;

    /// Feed raw received bytes → internal framing + decoding
    virtual void onRawData(ByteSpan data) = 0;

    /// Extract next fully decoded message, or nullopt if incomplete
    virtual std::optional<DecodedMessage> nextMessage() = 0;

    /// Encode an outbound message → raw bytes for the wire
    virtual ByteVec encode(const OutboundMessage& msg) = 0;

    /// Called when the session is established (for handshake / negotiation)
    /// Return false to reject the connection
    virtual bool onSessionReady(TcpSessionPtr session) { (void)session; return true; }

    /// Called when the session is closing
    virtual void onSessionClosing(TcpSessionPtr session) { (void)session; }

    /// Get the maximum package size this protocol supports
    virtual std::size_t maxPackageSize() const { return 64 * 1024 * 1024; }
};

/// Factory function type for creating protocol handlers
using ProtocolHandlerCreator = std::function<std::unique_ptr<IProtocolHandler>()>;

} // namespace tkn

#endif // __TKN_NET_IPROTOCOLHANDLER_H__
