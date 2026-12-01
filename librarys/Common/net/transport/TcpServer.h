/**
 *  TcpServer.h — TCP server with async accept loop
 *
 *  Uses IoContextPool for round-robin session distribution.
 *  Coroutine-based accept loop (C++20).
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_TCPSERVER_H__
#define __TKN_NET_TCPSERVER_H__

#include "platform/NetCommon.h"
#include "core/NetDefs.h"
#include "transport/SessionConfig.h"
#include "transport/TcpSession.h"

#include <boost/asio.hpp>
#include <boost/asio/ip/tcp.hpp>

#include <memory>
#include <functional>
#include <atomic>

namespace tkn {

class IoContextPool;
class IProtocolHandler;
class IMetrics;

class DLL_TRANS_NET TcpServer {
public:
    using Ptr             = std::shared_ptr<TcpServer>;
    using SessionHandler  = std::function<void(TcpSession::Ptr)>;
    using ProtocolHandlerCreator = std::function<std::unique_ptr<IProtocolHandler>()>;

    TcpServer(IoContextPool& pool, const ServerConfig& config);
    ~TcpServer();

    TcpServer(const TcpServer&) = delete;
    TcpServer& operator=(const TcpServer&) = delete;

    /// Start listening and accepting connections
    void start(SessionHandler onAccept);

    /// Stop accepting and close acceptor
    void stop();

    /// Set protocol handler creator (called per new session)
    void setProtocolHandlerCreator(ProtocolHandlerCreator creator);

    /// Set metrics
    void setMetrics(std::shared_ptr<IMetrics> metrics);

    bool isRunning() const noexcept { return m_running.load(); }
    std::uint16_t port() const noexcept;

private:
    void doAccept();

    IoContextPool&  m_pool;
    ServerConfig    m_config;
    boost::asio::ip::tcp::acceptor m_acceptor;
    std::atomic<bool> m_running{false};
    SessionHandler  m_onAccept;
    ProtocolHandlerCreator m_phCreator;
    std::shared_ptr<IMetrics> m_metrics;
};

} // namespace tkn

#endif // __TKN_NET_TCPSERVER_H__
