/**
 *  XtNetFactory.h — Xt vendor registration into NetFactory
 *
 *  Call tkn::xt::registerVendor() once at application startup
 *  to register the Xt protocol handler and RPC dispatcher.
 *
 *  Usage:
 *    tkn::NetFactory::instance().init(8);
 *    tkn::xt::registerVendor();
 *    std::shared_ptr<TcpSession> client = tkn::NetFactory::instance().createClient("Xt");
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_XT_XTNETFACTORY_H__
#define __TKN_NET_XT_XTNETFACTORY_H__

#include "NetCommon.h"
#include "NetFactory.h"
#include "XtProtocolHandler.h"
#include "XtRpcDispatcher.h"
#include "XtRpcSession.h"

namespace tkn::xt {

/// Register Xt protocol into NetFactory (call once at startup)
inline void registerVendor() {
    NetFactory::instance().registerVendor("Xt",
        // ProtocolHandler creator
        []() -> std::unique_ptr<IProtocolHandler> {
            return std::make_unique<XtProtocolHandler>();
        },
        // RpcDispatcher creator
        []() -> std::unique_ptr<IRpcDispatcher> {
            return std::make_unique<XtRpcDispatcher>();
        }
    );
}

/// Create an Xt RPC client session
/// @param tcpSession A connected TcpSession with Xt protocol injected
inline std::shared_ptr<XtRpcSession> createRpcSession(TcpSession::Ptr tcpSession) {
    auto session = std::make_shared<XtRpcSession>(std::move(tcpSession));
    session->setupCallbacks();
    return session;
}

} // namespace tkn::xt

#endif // __TKN_NET_XT_XTNETFACTORY_H__
