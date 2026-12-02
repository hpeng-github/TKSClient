/**
 *  IRpcDispatcher.h — RPC request dispatcher interface
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_IRPCDISPATCHER_H__
#define __TKN_NET_IRPCDISPATCHER_H__

#include "platform/NetCommon.h"
#include "core/NetDefs.h"
#include "protocol/DecodedMessage.h"

#include <functional>
#include <memory>
#include <cstdint>

namespace tkn {

class TcpSession;
using TcpSessionPtr = std::shared_ptr<TcpSession>;

class DLL_TRANS_NET IRpcDispatcher {
public:
    using Handler = std::function<void(
        const DecodedMessage& msg,
        TcpSessionPtr session)>;

    virtual ~IRpcDispatcher();

    virtual void registerHandler(r_uint16 cmd, Handler handler) = 0;
    virtual void unregisterHandler(r_uint16 cmd) = 0;
    virtual void dispatch(const DecodedMessage& msg, TcpSessionPtr session) = 0;
};

using RpcDispatcherCreator = std::function<std::unique_ptr<IRpcDispatcher>()>;

} // namespace tkn

#endif // __TKN_NET_IRPCDISPATCHER_H__
