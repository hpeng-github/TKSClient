#include "stdafx_3rd.h"
/**
 *  XtRpcFuture.cpp
 *
 *  @since  2026-11-16
 */
#include "stdafx_3rd.h"
#include "declspec_3rd.hpp"
#include "XtRpcFuture.h"
#include "NetError.h"

namespace tkn::xt {

XtRpcFuture::XtRpcFuture(boost::asio::io_context& ioc,
                         std::chrono::milliseconds timeout)
    : m_future(m_promise.get_future())
    , m_timer(ioc)
    , m_timeout(timeout)
{
    startTimeout(timeout);
}

XtRpcFuture::~XtRpcFuture()
{
    boost::system::error_code ec;
    m_timer.cancel(ec);
}

void XtRpcFuture::setValue(ByteVec result)
{
    if (m_ready.exchange(true))
        return;

    boost::system::error_code ec;
    m_timer.cancel(ec);

    if (m_multi.load()) {
        addMultiResponse(std::move(result));
    } else {
        m_promise.set_value(std::move(result));
    }
}

void XtRpcFuture::setError(std::error_code ec)
{
    if (m_ready.exchange(true))
        return;

    boost::system::error_code tEc;
    m_timer.cancel(tEc);
    {
        std::lock_guard<std::mutex> lk(m_mutex);
        m_error = ec;
    }

    // For promise: we can't set exception easily, so set empty value
    // Caller checks error() separately
    try {
        m_promise.set_value({});
    } catch (...) {
        // Already set
    }
}

Result<ByteVec> XtRpcFuture::get(std::chrono::milliseconds timeout)
{
    if (m_ready.load()) {
        std::lock_guard<std::mutex> lk(m_mutex);
        if (m_error)
            return Result<ByteVec>(m_error);
    }

    std::future_status status = m_future.wait_for(timeout);
    if (status == std::future_status::timeout) {
        return Result<ByteVec>(make_error_code(NetErrc::ConnectionTimeout));
    }

    std::lock_guard<std::mutex> lk(m_mutex);
    if (m_error)
        return Result<ByteVec>(m_error);

    return Result<ByteVec>(m_future.get());
}

boost::asio::awaitable<ByteVec> XtRpcFuture::awaitGet()
{
    std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
    while (!m_ready.load()) {
        std::chrono::steady_clock::duration elapsed = std::chrono::steady_clock::now() - start;
        if (elapsed >= m_timeout)
            throw boost::system::system_error(
                boost::system::errc::make_error_code(
                    boost::system::errc::timed_out));

        // Wait with a short timer instead of busy-posting
        boost::asio::steady_timer timer(co_await boost::asio::this_coro::executor,
                                        std::chrono::milliseconds(10));
        co_await timer.async_wait(boost::asio::use_awaitable);
    }

    std::lock_guard<std::mutex> lk(m_mutex);
    if (m_error)
        throw boost::system::system_error(
            boost::system::error_code(m_error));

    co_return m_future.get();
}

bool XtRpcFuture::isReady() const
{
    return m_ready.load();
}

void XtRpcFuture::setMultiResponse(bool multi)
{
    m_multi.store(multi);
}

bool XtRpcFuture::isMultiResponse() const
{
    return m_multi.load();
}

void XtRpcFuture::addMultiResponse(ByteVec response)
{
    std::lock_guard<std::mutex> lk(m_mutex);
    if (m_multiCb)
        m_multiCb(response);
}

void XtRpcFuture::endMultiResponse()
{
    if (m_ready.exchange(true))
        return;

    boost::system::error_code ec;
    m_timer.cancel(ec);

    try {
        m_promise.set_value({});
    } catch (...) {}
}

void XtRpcFuture::startTimeout(std::chrono::milliseconds timeout)
{
    m_timer.expires_from_now(timeout);
    m_timer.async_wait([this](const boost::system::error_code& ec) {
        if (ec)
            return;
        if (!m_ready.exchange(true)) {
            {
                std::lock_guard<std::mutex> lk(m_mutex);
                m_error = make_error_code(NetErrc::ConnectionTimeout);
            }
            try {
                m_promise.set_value({});
            } catch (...) {}
        }
    });
}

} // namespace tkn::xt
