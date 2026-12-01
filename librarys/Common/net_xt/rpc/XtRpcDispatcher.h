/**
 *  XtRpcDispatcher.h — Xt RPC request dispatcher (implements IRpcDispatcher)
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_XT_XTRPCDISPATCHER_H__
#define __TKN_NET_XT_XTRPCDISPATCHER_H__

#include "NetCommon.h"
#include "IRpcDispatcher.h"
#include "XtRpcTypes.h"
#include "XtNetCommand.h"

#include <unordered_map>
#include <shared_mutex>

namespace tkn::xt {

class DLL_TRANS_NET_XT XtRpcDispatcher : public tkn::IRpcDispatcher {
public:
    XtRpcDispatcher() = default;
    ~XtRpcDispatcher() override = default;

    // ── IRpcDispatcher ────────────────────────────────────

    void registerHandler(std::uint16_t cmd, Handler handler) override;
    void unregisterHandler(std::uint16_t cmd) override;
    void dispatch(const DecodedMessage& msg, TcpSessionPtr session) override;

    // ── Xt-specific ───────────────────────────────────────

    /// Register using XtCmd type-safe enum
    void registerHandler(XtCmd cmd, Handler handler) {
        registerHandler(static_cast<std::uint16_t>(cmd), std::move(handler));
    }

    /// Get registered command count
    std::size_t handlerCount() const;

private:
    std::unordered_map<std::uint16_t, Handler> m_handlers;
    mutable std::shared_mutex                  m_mutex;
};

} // namespace tkn::xt

#endif // __TKN_NET_XT_XTRPCDISPATCHER_H__
