/**
 *  TcpSession.cpp — unified TCP session implementation
 *
 *  @since  2026-11-16
 */
#include "stdafx_3rd.h"
#include "declspec_3rd.hpp"
#include "transport/TcpSession.h"

#include "platform/SocketOps.h"
#include "core/IoContextPool.h"
#include "protocol/IProtocolHandler.h"
#include "core/IMetrics.h"

#include <boost/asio.hpp>
#include <boost/asio/steady_timer.hpp>

#include <cstring>
#include <chrono>

namespace tkn {

TcpSession::TcpSession(boost::asio::ip::tcp::socket socket,
                       boost::asio::io_context::strand strand,
                       SessionConfig config)
    : m_socket(std::move(socket))
    , m_strand(std::move(strand))
    , m_config(std::move(config))
    , m_keepaliveTimer(m_strand.context())
    , m_timeoutTimer(m_strand.context())
{
}

TcpSession::Ptr TcpSession::create(boost::asio::ip::tcp::socket socket,
                                   boost::asio::io_context::strand strand,
                                   SessionConfig config)
{
    return Ptr(new TcpSession(std::move(socket), std::move(strand), std::move(config)));
}

TcpSession::Ptr TcpSession::create(boost::asio::io_context& ioc,
                                   boost::asio::io_context::strand strand,
                                   SessionConfig config)
{
    return Ptr(new TcpSession(boost::asio::ip::tcp::socket(ioc), std::move(strand), std::move(config)));
}

TcpSession::~TcpSession()
{
    stop();
}

void TcpSession::applySocketOptions()
{
    std::error_code ec;
    boost::asio::ip::tcp::socket::native_handle_type fd = m_socket.native_handle();

    if (m_config.noDelay)
        socket_ops::setNoDelay(fd, true, ec);

    if (m_config.sendBufferSize > 0)
        socket_ops::setSendBufferSize(fd, m_config.sendBufferSize, ec);

    if (m_config.recvBufferSize > 0)
        socket_ops::setRecvBufferSize(fd, m_config.recvBufferSize, ec);

    if (m_config.keepaliveInterval.count() > 0)
        socket_ops::setKeepAlive(fd, m_config.keepaliveInterval, ec);

    // Cache endpoints
    ec.clear();
    m_localEndpoint = socket_ops::getLocalEndpoint(fd, ec);
    ec.clear();
    m_remoteEndpoint = socket_ops::getRemoteEndpoint(fd, ec);
}

void TcpSession::start()
{
    if (m_running.exchange(true))
        return;

    m_connected.store(true);
    applySocketOptions();

    // Notify protocol handler
    if (m_protocolHandler) {
        TcpSession::Ptr self = shared_from_this();
        m_strand.post([self]() {
            if (self->m_protocolHandler)
                self->m_protocolHandler->onSessionReady(self);
        });
    }

    doRecv();
    startKeepaliveTimer();
    startTimeoutTimer();
}

void TcpSession::stop()
{
    if (!m_running.exchange(false))
        return;

    m_connected.store(false);

    boost::system::error_code ec;
    m_socket.cancel(ec);
    m_socket.close(ec);
    m_keepaliveTimer.cancel(ec);
    m_timeoutTimer.cancel(ec);

    if (m_protocolHandler) {
        try {
            TcpSession::Ptr self = shared_from_this();
            m_protocolHandler->onSessionClosing(self);
        } catch (const std::bad_weak_ptr&) {
            // Object is being destroyed — skip notification
        }
    }
}

void TcpSession::close()
{
    // Graceful: flush send queue, then close
    TcpSession::Ptr self = shared_from_this();
    m_strand.post([self]() {
        if (self->m_sendQueue.empty()) {
            self->stop();
            self->handleClosed();
        } else {
            // Wait for send queue to drain, then close
            self->m_running.store(false);  // stop accepting new sends
            self->doSend();  // trigger drain of pending queue
        }
    });
}

void TcpSession::clearHandlers()
{
    TcpSession::Ptr self = shared_from_this();
    m_strand.post([self]() {
        self->m_onData = nullptr;
        self->m_onError = nullptr;
        self->m_onClose = nullptr;
        self->m_onDecoded = nullptr;
    });
}

void TcpSession::doRecv()
{
    if (!m_running.load() || !m_connected.load())
        return;

    TcpSession::Ptr self = shared_from_this();
    m_socket.async_read_some(
        boost::asio::buffer(m_recvBuf),
        m_strand.wrap([self](const boost::system::error_code& ec, std::size_t n) {
            self->handleRecv(ec, n);
        }));
}

void TcpSession::handleRecv(const boost::system::error_code& ec, std::size_t bytesTransferred)
{
    if (ec) {
        // Normal close
        if (ec == boost::asio::error::eof ||
            ec == boost::asio::error::operation_aborted ||
            ec == boost::asio::error::connection_reset)
        {
            handleClosed();
        } else {
            handleError(std::error_code(ec.value(), std::system_category()));
        }
        return;
    }

    // Update last activity
    m_timeoutTimer.expires_from_now(m_config.timeout);
    startTimeoutTimer();

    ByteSpan data(m_recvBuf.data(), bytesTransferred);

    // Metrics
    if (m_metrics)
        m_metrics->onBytesRecv(m_remoteEndpoint, bytesTransferred);

    // Route to protocol handler for framing
    if (m_protocolHandler) {
        m_protocolHandler->onRawData(data);
        while (std::optional<DecodedMessage> msg = m_protocolHandler->nextMessage()) {
            if (m_onDecoded)
                m_onDecoded(std::move(*msg));
        }
    } else if (m_onData) {
        // Raw data mode (no protocol handler)
        m_onData(shared_from_this(), data);
    }

    // Continue receiving
    doRecv();
}

void TcpSession::doSend()
{
    if (m_sendQueue.empty() || m_sending.exchange(true))
        return;

    TcpSession::Ptr self = shared_from_this();
    // 将发送队列移动到独立缓冲区, 防止 async_write_some 在途期间
    // m_sendQueue 被 insert 导致 vector 重分配使缓冲区指针悬空 (崩溃根因)
    std::shared_ptr<std::vector<Byte> > buf = std::make_shared<std::vector<Byte> >(std::move(m_sendQueue));
    m_sendQueue.clear();
    m_socket.async_write_some(
        boost::asio::buffer(*buf),
        m_strand.wrap([self, buf](const boost::system::error_code& ec, std::size_t n) {
            self->handleSend(ec, n, buf);
        }));
}

void TcpSession::handleSend(const boost::system::error_code& ec, std::size_t bytesTransferred,
                            std::shared_ptr<std::vector<Byte> > buf)
{
    m_sending.store(false);

    if (ec) {
        // 发送失败: 将未发送数据放回队列头部
        if (buf && !buf->empty())
            m_sendQueue.insert(m_sendQueue.begin(), buf->begin(), buf->end());
        handleError(std::error_code(ec.value(), std::system_category()));
        return;
    }

    // 将未发送的剩余数据放回队列头部
    if (buf && bytesTransferred < buf->size())
    {
        m_sendQueue.insert(m_sendQueue.begin(),
                          buf->begin() + bytesTransferred, buf->end());
    }

    if (m_metrics)
        m_metrics->onBytesSent(m_remoteEndpoint, bytesTransferred);

    // Continue sending if more data queued
    if (!m_sendQueue.empty()) {
        doSend();
    } else if (!m_running.load()) {
        // Graceful close after drain
        stop();
        handleClosed();
    }
}

boost::asio::awaitable<std::size_t> TcpSession::send(ByteSpan data)
{
    if (!m_connected.load())
        co_return 0;

    // Copy data before any suspension (ByteSpan is non-owning view)
    ByteVec buf(data.begin(), data.end());

    TcpSession::Ptr self = shared_from_this();
    co_await boost::asio::post(m_strand, boost::asio::use_awaitable);

    // Backpressure check (inside strand — thread-safe)
    if (m_sendQueue.size() >= m_config.sendHighWatermark) {
        if (m_config.sendPolicy == SendPolicy::Reject) {
            co_return 0;
        }
        // For Block policy: yield until below watermark
        while (m_sendQueue.size() >= m_config.sendHighWatermark && m_running.load()) {
            co_await boost::asio::post(m_strand, boost::asio::use_awaitable);
        }
        if (!m_running.load())
            co_return 0;
    }

    m_sendQueue.insert(m_sendQueue.end(), buf.begin(), buf.end());
    doSend();

    co_return buf.size();
}

void TcpSession::sendAsync(ByteSpan data,
    std::function<void(std::error_code, std::size_t)> cb)
{
    if (!m_connected.load()) {
        if (cb) cb(make_error_code(NetErrc::NotConnected), 0);
        return;
    }

    TcpSession::Ptr self = shared_from_this();
    ByteVec buf(data.begin(), data.end());
    m_strand.post([self, buf = std::move(buf), cb = std::move(cb)]() {
        // Backpressure check
        if (self->m_sendQueue.size() >= self->m_config.sendHighWatermark) {
            if (self->m_config.sendPolicy == SendPolicy::Reject) {
                if (cb) cb(make_error_code(NetErrc::SendBufferFull), 0);
                return;
            }
        }

        self->m_sendQueue.insert(self->m_sendQueue.end(), buf.begin(), buf.end());
        self->doSend();

        if (cb) cb({}, buf.size());
    });
}

boost::asio::awaitable<std::size_t> TcpSession::sendEncoded(ByteVec encoded)
{
    std::size_t sz = encoded.size();
    TcpSession::Ptr self = shared_from_this();
    co_await boost::asio::post(m_strand, boost::asio::use_awaitable);

    m_sendQueue.insert(m_sendQueue.end(), encoded.begin(), encoded.end());
    doSend();

    co_return sz;
}

boost::asio::awaitable<TcpSession::Ptr> TcpSession::connect(
    boost::asio::io_context& ioc,
    IoContextPool& pool,
    std::string_view host,
    r_uint16 port,
    SessionConfig config)
{
    boost::asio::any_io_executor executor = co_await boost::asio::this_coro::executor;
    // Use the same io_context for strand and socket to avoid mismatch
    boost::asio::io_context::strand strand = boost::asio::io_context::strand(ioc);

    // Async DNS resolution
    boost::asio::ip::tcp::resolver resolver = boost::asio::ip::tcp::resolver(executor);
    boost::asio::ip::tcp::resolver::results_type endpoints = co_await resolver.async_resolve(
        std::string(host), std::to_string(port),
        boost::asio::use_awaitable);

    // Create session with unconnected socket
    TcpSession::Ptr session = create(ioc, strand, std::move(config));

    // Async connect
    co_await boost::asio::async_connect(
        session->m_socket, endpoints,
        boost::asio::use_awaitable);

    session->m_connected.store(true);
    session->start();

    co_return session;
}

void TcpSession::startKeepaliveTimer()
{
    if (m_config.keepaliveInterval.count() == 0)
        return;

    TcpSession::Ptr self = shared_from_this();
    m_keepaliveTimer.expires_from_now(m_config.keepaliveInterval);
    m_keepaliveTimer.async_wait(
        m_strand.wrap([self](const boost::system::error_code& ec) {
            if (ec || !self->m_running.load())
                return;
            // Send a no-op keepalive byte or just reset timer
            self->startKeepaliveTimer();
        }));
}

void TcpSession::startTimeoutTimer()
{
    if (m_config.timeout.count() == 0)
        return;

    TcpSession::Ptr self = shared_from_this();
    m_timeoutTimer.expires_from_now(m_config.timeout);
    m_timeoutTimer.async_wait(
        m_strand.wrap([self](const boost::system::error_code& ec) {
            if (ec || !self->m_running.load())
                return;
            // Timeout expired — close connection
            self->handleError(make_error_code(NetErrc::ConnectionTimeout));
            self->stop();
            self->handleClosed();
        }));
}

void TcpSession::setKeepAlive(std::chrono::seconds interval)
{
    m_config.keepaliveInterval = interval;
    if (m_connected.load()) {
        std::error_code ec;
        socket_ops::setKeepAlive(m_socket.native_handle(), interval, ec);
    }
}

void TcpSession::setTimeout(std::chrono::seconds timeout)
{
    m_config.timeout = timeout;
}

void TcpSession::setNoDelay(bool on)
{
    m_config.noDelay = on;
    if (m_connected.load()) {
        std::error_code ec;
        socket_ops::setNoDelay(m_socket.native_handle(), on, ec);
    }
}

void TcpSession::handleError(std::error_code ec)
{
    if (m_onError)
        m_onError(shared_from_this(), ec);
}

void TcpSession::handleClosed()
{
    m_connected.store(false);
    m_running.store(false);

    if (m_metrics)
        m_metrics->onDisconnect(m_remoteEndpoint, {});

    if (m_onClose)
        m_onClose(shared_from_this());
}

void TcpSession::setProtocolHandler(std::unique_ptr<IProtocolHandler> handler)
{
    m_protocolHandler = std::move(handler);
}

} // namespace tkn
