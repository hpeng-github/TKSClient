/**
 *  XtRpcTypes.h — Xt RPC callback types and constants
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_XT_XTRPCTYPES_H__
#define __TKN_NET_XT_XTRPCTYPES_H__

#include "NetDefs.h"

#include <functional>
#include <cstdint>

namespace tkn::xt {

/// Callback for async RPC response
using XtCallbackFunc = std::function<void(const ByteVec& response)>;

/// Callback for subscribe/push data
using XtSubCallbackFunc = std::function<void(const ByteVec& data)>;

/// Callback for push (binary)
using XtPushFunc = std::function<void(std::uint16_t cmd, ByteSpan data)>;

/// Callback for notification
using XtNotificationFunc = std::function<void(std::uint16_t cmd, ByteSpan data)>;

/// Callback for server-side request processing
using XtProcessFunc = std::function<void(
    const ByteVec& request,
    std::uint32_t seq,
    TcpSessionPtr session)>;

/// Status codes for Xt RPC responses
enum class XtRpcStatus : std::uint8_t {
    Ok         = 0,
    Error      = 1,
    NotFound   = 2,
    Timeout    = 3,
    Rejected   = 4,
};

} // namespace tkn::xt

#endif // __TKN_NET_XT_XTRPCTYPES_H__
