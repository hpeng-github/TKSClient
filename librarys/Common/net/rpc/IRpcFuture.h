/**
 *  IRpcFuture.h — async RPC result interface
 *
 *  Replaces old library's IResult with std::promise/future + coroutine support.
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_IRPCFUTURE_H__
#define __TKN_NET_IRPCFUTURE_H__

#include "platform/NetCommon.h"
#include "core/NetDefs.h"
#include "core/Result.h"

#include <chrono>
#include <system_error>

#include <boost/asio/awaitable.hpp>

namespace tkn {

class DLL_TRANS_NET IRpcFuture {
public:
    virtual ~IRpcFuture();

    /// Fulfill with a result
    virtual void setValue(ByteVec result) = 0;

    /// Fulfill with an error
    virtual void setError(std::error_code ec) = 0;

    /// Synchronous get with timeout
    virtual Result<ByteVec> get(std::chrono::milliseconds timeout
        = std::chrono::seconds(30)) = 0;

    /// Coroutine-based await
    virtual boost::asio::awaitable<ByteVec> awaitGet() = 0;

    /// Check if already fulfilled
    virtual bool isReady() const = 0;

    /// Multi-response support (one request → multiple responses)
    virtual void setMultiResponse(bool multi) = 0;
    virtual bool isMultiResponse() const = 0;
};

using RpcFuturePtr = std::shared_ptr<IRpcFuture>;

} // namespace tkn

#endif // __TKN_NET_IRPCFUTURE_H__
