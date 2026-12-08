/**
 *  TcpServer.cpp
 *
 *  @since  2026-11-16
 */
#include "stdafx_3rd.h"
#include "declspec_3rd.hpp"
#include "transport/TcpServer.h"

#include "core/IoContextPool.h"
#include "transport/TcpSession.h"
#include "protocol/IProtocolHandler.h"
#include "core/IMetrics.h"
#include "platform/SocketOps.h"

#include <boost/asio.hpp>

namespace tkn {

TcpServer::TcpServer(IoContextPool& pool, const ServerConfig& config)
    : m_pool(pool)
    , m_config(config)
    , m_acceptor(pool.getNext())
{
}

TcpServer::~TcpServer()
{
    stop();
}

r_uint16 TcpServer::port() const noexcept
{
    return m_config.port;
}

void TcpServer::setProtocolHandlerCreator(ProtocolHandlerCreator creator)
{
    m_phCreator = std::move(creator);
}

void TcpServer::setMetrics(std::shared_ptr<IMetrics> metrics)
{
    m_metrics = std::move(metrics);
}

void TcpServer::start(SessionHandler onAccept)
{
    if (m_running.exchange(true))
        return;

    m_onAccept = std::move(onAccept);

    boost::system::error_code ec;

    // Open acceptor
    m_acceptor.open(boost::asio::ip::tcp::v6(), ec);
    if (ec) {
        // Fallback to IPv4
        m_acceptor.open(boost::asio::ip::tcp::v4(), ec);
        if (ec) {
            m_running.store(false);
            return;
        }
    }

    // Set options
    if (m_config.dualStack) {
        // Allow IPv4-mapped IPv6 addresses
        m_acceptor.set_option(boost::asio::ip::v6_only(false), ec);
    }

    // SO_REUSEADDR
    std::error_code optsEc;
    socket_ops::setReuseAddr(m_acceptor.native_handle(), true, optsEc);

    // Bind
    boost::asio::ip::tcp::endpoint endpoint = boost::asio::ip::tcp::endpoint(
        boost::asio::ip::address_v6::any(), m_config.port);

    if (!m_config.bindAddress.empty()) {
        boost::asio::ip::address addr = boost::asio::ip::make_address(m_config.bindAddress, ec);
        if (!ec) {
            endpoint = boost::asio::ip::tcp::endpoint(addr, m_config.port);
        }
    }

    m_acceptor.bind(endpoint, ec);
    if (ec) {
        m_running.store(false);
        return;
    }

    // Listen
    m_acceptor.listen(static_cast<r_int32>(m_config.backlog), ec);
    if (ec) {
        m_running.store(false);
        return;
    }

    // Update actual port (in case port was 0 = automatically assigned)
    m_config.port = m_acceptor.local_endpoint().port();

    doAccept();
}

void TcpServer::doAccept()
{
    if (!m_running.load())
        return;

    // Create socket on next io_context (round-robin)
    boost::asio::io_context& ioc = m_pool.getNext();
    boost::asio::io_context::strand strand = boost::asio::io_context::strand(ioc);

    boost::asio::ip::tcp::socket socket = boost::asio::ip::tcp::socket(ioc);

    m_acceptor.async_accept(socket,
        [this, socket = std::move(socket), strand = std::move(strand)](
            const boost::system::error_code& ec) mutable {

        if (!m_running.load())
            return;

        if (ec) {
            // Retry accept after error
            doAccept();
            return;
        }

        // Create session
        TcpSession::Ptr session = TcpSession::create(std::move(socket), strand, m_config.sessionDefaults);

        // Inject protocol handler
        if (m_phCreator)
            session->setProtocolHandler(m_phCreator());

        // Inject metrics
        if (m_metrics)
            session->setMetrics(m_metrics);

        // Start session
        session->start();

        // Notify handler
        if (m_onAccept)
            m_onAccept(session);

        // Continue accepting
        doAccept();
    });
}

void TcpServer::stop()
{
    if (!m_running.exchange(false))
        return;

    boost::system::error_code ec;
    m_acceptor.cancel(ec);
    m_acceptor.close(ec);
}

} // namespace tkn
