/**
 *  IRpcSession.h — RPC session interface (server/client unified)
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_IRPCSESSION_H__
#define __TKN_NET_IRPCSESSION_H__

#include "platform/NetCommon.h"
#include "core/NetDefs.h"
#include "rpc/IRpcFuture.h"

#include <functional>
#include <cstdint>
#include <chrono>

namespace tkn {

class IRpcDispatcher;

class DLL_TRANS_NET IRpcSession {
public:
    using ConnectedHandler    = std::function<void()>;
    using DisconnectedHandler = std::function<void(std::error_code)>;
    using ErrorHandler        = std::function<void(std::error_code)>;

    virtual ~IRpcSession();

    /// Set the RPC dispatcher (for server-side request handling)
    virtual void setDispatcher(std::shared_ptr<IRpcDispatcher> dispatcher) = 0;

    /// Send a request and wait for response (sync)
    virtual RpcFuturePtr request(std::uint16_t cmd, ByteSpan payload,
        std::chrono::milliseconds timeout = std::chrono::seconds(30)) = 0;

    /// Send a one-way notification (no response expected)
    virtual void notify(std::uint16_t cmd, ByteSpan payload) = 0;

    /// Send a push message (server → client, no response)
    virtual void push(std::uint16_t cmd, ByteSpan payload) = 0;

    /// Subscribe to a command
    virtual RpcFuturePtr subscribe(std::uint16_t cmd, ByteSpan payload) = 0;

    /// Lifecycle handlers
    virtual void setConnectedHandler(ConnectedHandler h) = 0;
    virtual void setDisconnectedHandler(DisconnectedHandler h) = 0;
    virtual void setErrorHandler(ErrorHandler h) = 0;
};

} // namespace tkn

#endif // __TKN_NET_IRPCSESSION_H__
