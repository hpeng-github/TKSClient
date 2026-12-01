/**
 *  XtNetCommand.h — Xt protocol command IDs
 *
 *  Type-safe enum class for Xt command identifiers.
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_XT_XTNETCOMMAND_H__
#define __TKN_NET_XT_XTNETCOMMAND_H__

#include <cstdint>

namespace tkn::xt {

/// Xt protocol command IDs (compatible with old NetCommand.h)
enum class XtCmd : std::uint16_t {
    Rpc            = 0x0001,   ///< RPC request/response
    Heartbeat      = 0x0002,   ///< Keepalive heartbeat
    Handshake      = 0x0003,   ///< Connection handshake
    Login          = 0x0004,   ///< Authentication

    Subscribe      = 0x0010,   ///< Subscribe to data stream
    Unsubscribe    = 0x0011,   ///< Unsubscribe
    Push           = 0x0020,   ///< Server push data
    Notification   = 0x0030,   ///< One-way notification

    MultiResp      = 0x0040,   ///< Multi-response (one request → many responses)
    MultiRespEnd   = 0x0041,   ///< End of multi-response

    // Quote-specific commands
    RequestTradeDates = 0x0100,
    RequestStockList  = 0x0101,
    RequestAllQuotes  = 0x0102,
    RequestETFList    = 0x0103,
    SubscribeQuotes   = 0x0104,
    UnsubscribeQuotes = 0x0105,
};

/// Underlying type conversion
inline std::uint16_t toUnderlying(XtCmd cmd) noexcept {
    return static_cast<std::uint16_t>(cmd);
}

} // namespace tkn::xt

#endif // __TKN_NET_XT_XTNETCOMMAND_H__
