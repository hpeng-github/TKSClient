/**
 *  XtRpcFuture.h — Xt RPC async result (implements IRpcFuture)
 *
 *  Based on std::promise/future + boost::asio::steady_timer for timeout.
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_XT_XTRPCFUTURE_H__
#define __TKN_NET_XT_XTRPCFUTURE_H__

#include "NetCommon.h"
#include "IRpcFuture.h"
#include "Result.h"

#include <boost/asio.hpp>
#include <boost/asio/steady_timer.hpp>

#include <future>
#include <mutex>
#include <atomic>
#include <vector>
#include <functional>

namespace tkn::xt {

class DLL_TRANS_NET_XT XtRpcFuture : public tkn::IRpcFuture {
public:
    explicit XtRpcFuture(boost::asio::io_context& ioc,
                         std::chrono::milliseconds timeout = std::chrono::seconds(30));
    ~XtRpcFuture() override;

    // ── IRpcFuture ────────────────────────────────────────

    void setValue(ByteVec result) override;
    void setError(std::error_code ec) override;
    Result<ByteVec> get(std::chrono::milliseconds timeout
        = std::chrono::seconds(30)) override;
    boost::asio::awaitable<ByteVec> awaitGet() override;
    bool isReady() const override;
    void setMultiResponse(bool multi) override;
    bool isMultiResponse() const override;

    // ── Multi-response support ────────────────────────────

    using MultiResponseCallback = std::function<void(const ByteVec&)>;

    /// Set callback for each response in multi-response mode
    void setMultiCallback(MultiResponseCallback cb) { m_multiCb = std::move(cb); }

    /// In multi-response mode, add a response (calls callback)
    void addMultiResponse(ByteVec response);

    /// Signal end of multi-response
    void endMultiResponse();

private:
    void startTimeout(std::chrono::milliseconds timeout);

    std::promise<ByteVec>            m_promise;
    std::shared_future<ByteVec>      m_future;
    std::atomic<bool>                m_ready{false};
    std::atomic<bool>                m_multi{false};
    std::mutex                       m_mutex;
    MultiResponseCallback            m_multiCb;
    boost::asio::steady_timer        m_timer;
    std::chrono::milliseconds        m_timeout;
    std::error_code                  m_error;
};

} // namespace tkn::xt

#endif // __TKN_NET_XT_XTRPCFUTURE_H__
