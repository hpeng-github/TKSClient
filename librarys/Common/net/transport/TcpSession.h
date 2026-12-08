/**
 *  TcpSession.h — unified TCP session (server accepted + client connected)
 *
 *  Protocol-agnostic: delegates framing/encoding to IProtocolHandler.
 *  Uses boost::asio::strand for per-connection serialization.
 *  Supports both coroutine (co_await) and callback modes.
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_TCPSESSION_H__
#define __TKN_NET_TCPSESSION_H__

#include "platform/NetCommon.h"
#include "core/NetDefs.h"
#include "transport/SessionConfig.h"
#include "core/Result.h"
#include "protocol/DecodedMessage.h"

#include <boost/asio.hpp>
#include <boost/asio/steady_timer.hpp>

#include <memory>
#include <functional>
#include <atomic>
#include <array>
#include <vector>
#include <mutex>
#include <string>
#include <string_view>
#include <cstdint>

namespace tkn {

class IProtocolHandler;
class IMetrics;
class IoContextPool;

class DLL_TRANS_NET TcpSession : public std::enable_shared_from_this<TcpSession> {
public:
    using Ptr              = std::shared_ptr<TcpSession>;
    using DataHandler      = std::function<void(Ptr, ByteSpan)>;
    using ErrorHandler     = std::function<void(Ptr, std::error_code)>;
    using CloseHandler     = std::function<void(Ptr)>;
    using DecodedHandler   = std::function<void(DecodedMessage)>;
    using ConnectHandler   = std::function<void(Ptr, std::error_code)>;

    static constexpr std::size_t kRecvBufSize = 8192;

    /// Create from an already-connected (accepted) socket
    static Ptr create(boost::asio::ip::tcp::socket socket,
                      boost::asio::io_context::strand strand,
                      SessionConfig config = {});

    /// Create a fresh session for client-side connect (socket not yet connected)
    static Ptr create(boost::asio::io_context& ioc,
                      boost::asio::io_context::strand strand,
                      SessionConfig config = {});

    ~TcpSession();

    TcpSession(const TcpSession&) = delete;
    TcpSession& operator=(const TcpSession&) = delete;

    // ── Lifecycle ──────────────────────────────────────────

    /// Start reading after connection is established
    void start();

    /// Stop reading and close socket
    void stop();

    /// Graceful close (flush send queue then close)
    void close();

    /// Clear all handlers (posted to strand for thread safety)
    void clearHandlers();

    /// Connect to remote (coroutine)
    static boost::asio::awaitable<Ptr> connect(
        boost::asio::io_context& ioc,
        IoContextPool& pool,
        std::string_view host,
        r_uint16 port,
        SessionConfig config = {});

    // ── Send ───────────────────────────────────────────────

    /// Send raw bytes (coroutine — suspends on backpressure)
    boost::asio::awaitable<std::size_t> send(ByteSpan data);

    /// Send raw bytes asynchronously (callback mode)
    void sendAsync(ByteSpan data,
        std::function<void(std::error_code, std::size_t)> cb = {});

    /// Send a pre-encoded protocol message
    boost::asio::awaitable<std::size_t> sendEncoded(ByteVec encoded);

    // ── Protocol handler ───────────────────────────────────

    void setProtocolHandler(std::unique_ptr<IProtocolHandler> handler);
    IProtocolHandler* protocolHandler() const { return m_protocolHandler.get(); }

    /// Called when protocol handler produces a decoded message
    void setDecodedHandler(DecodedHandler handler) { m_onDecoded = std::move(handler); }

    // ── Callbacks ──────────────────────────────────────────

    void setDataHandler(DataHandler h)     { m_onData = std::move(h); }
    void setErrorHandler(ErrorHandler h)   { m_onError = std::move(h); }
    void setCloseHandler(CloseHandler h)   { m_onClose = std::move(h); }

    // ── Configuration ──────────────────────────────────────

    void setKeepAlive(std::chrono::seconds interval);
    void setTimeout(std::chrono::seconds timeout);
    void setNoDelay(bool on);
    const SessionConfig& config() const { return m_config; }

    // ── Metrics ────────────────────────────────────────────

    void setMetrics(std::shared_ptr<IMetrics> metrics) { m_metrics = std::move(metrics); }

    // ── State ──────────────────────────────────────────────

    bool isConnected() const noexcept { return m_connected.load(); }
    bool isRunning() const noexcept   { return m_running.load(); }
    std::string remoteEndpoint() const { return m_remoteEndpoint; }
    std::string localEndpoint() const  { return m_localEndpoint; }
    std::size_t pendingSendBytes() const noexcept { return m_sendQueue.size(); }

    /// Get the io_context this session runs on (for timers, etc.)
    boost::asio::io_context& ioContext() { return m_strand.context(); }

private:
    TcpSession(boost::asio::ip::tcp::socket socket,
               boost::asio::io_context::strand strand,
               SessionConfig config);

    void doRecv();
    void handleRecv(const boost::system::error_code& ec, std::size_t bytesTransferred);
    void doSend();
    void handleSend(const boost::system::error_code& ec, std::size_t bytesTransferred,
                    std::shared_ptr<std::vector<Byte> > buf = nullptr);
    void handleError(std::error_code ec);
    void handleClosed();
    void startKeepaliveTimer();
    void startTimeoutTimer();
    void checkTimeout();
    void applySocketOptions();

    boost::asio::ip::tcp::socket m_socket;
    boost::asio::io_context::strand m_strand;
    SessionConfig m_config;

    std::array<Byte, kRecvBufSize> m_recvBuf;
    std::vector<Byte>              m_sendQueue;     ///< pending send data
    std::atomic<bool>              m_sending{false};

    boost::asio::steady_timer      m_keepaliveTimer;
    boost::asio::steady_timer      m_timeoutTimer;

    std::atomic<bool>              m_connected{false};
    std::atomic<bool>              m_running{false};
    std::string                    m_remoteEndpoint;
    std::string                    m_localEndpoint;

    std::unique_ptr<IProtocolHandler> m_protocolHandler;
    std::shared_ptr<IMetrics>         m_metrics;

    // Callbacks
    DataHandler      m_onData;
    ErrorHandler     m_onError;
    CloseHandler     m_onClose;
    DecodedHandler   m_onDecoded;
};

using TcpSessionPtr = TcpSession::Ptr;

} // namespace tkn

#endif // __TKN_NET_TCPSESSION_H__
