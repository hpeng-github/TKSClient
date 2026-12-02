/**
 *  NetFactory.cpp
 *
 *  @since  2026-11-16
 */
#include "stdafx_3rd.h"
#include "declspec_3rd.hpp"
#include "NetFactory.h"

#include "core/IoContextPool.h"
#include "transport/TcpServer.h"
#include "transport/TcpSession.h"
#include "protocol/IProtocolHandler.h"
#include "rpc/IRpcDispatcher.h"
#include "core/IMetrics.h"

namespace tkn {

NetFactory& NetFactory::instance()
{
    static NetFactory s_instance;
    return s_instance;
}

NetFactory::NetFactory() = default;
NetFactory::~NetFactory() = default;

void NetFactory::init(std::size_t ioThreads)
{
    if (m_initialized)
        return;

    if (ioThreads == 0)
        ioThreads = std::thread::hardware_concurrency();
    if (ioThreads == 0)
        ioThreads = 4;

    m_ioPool = std::make_unique<IoContextPool>(ioThreads);
    m_ioPool->start();
    m_initialized = true;
}

void NetFactory::shutdown()
{
    if (!m_initialized)
        return;
    m_ioPool->shutdown();
    m_ioPool.reset();
    m_vendors.clear();
    m_metrics.reset();
    m_initialized = false;
}

void NetFactory::registerVendor(std::string_view vendorID,
                                ProtocolHandlerCreator phCreator,
                                RpcDispatcherCreator rdCreator)
{
    m_vendors[std::string(vendorID)] = {
        std::move(phCreator),
        std::move(rdCreator)
    };
}

std::shared_ptr<TcpServer> NetFactory::createServer(const ServerConfig& config,
                                                     std::string_view vendor)
{
    if (!m_initialized)
        init();

    std::shared_ptr<TcpServer> server = std::make_shared<TcpServer>(*m_ioPool, config);

    if (m_metrics)
        server->setMetrics(m_metrics);

    // Find vendor protocol handler creator
    if (!vendor.empty()) {
        std::unordered_map<std::string, VendorEntry>::iterator it = m_vendors.find(std::string(vendor));
        if (it != m_vendors.end()) {
            server->setProtocolHandlerCreator(it->second.phCreator);
        }
    }

    return server;
}

std::shared_ptr<TcpSession> NetFactory::createClient(SessionConfig config,
                                                     std::string_view vendor)
{
    if (!m_initialized)
        init();

    boost::asio::io_context& ioc = m_ioPool->getNext();
    boost::asio::io_context::strand strand = boost::asio::io_context::strand(ioc);

    TcpSession::Ptr session = TcpSession::create(ioc, strand, std::move(config));

    if (m_metrics)
        session->setMetrics(m_metrics);

    // Inject protocol handler if vendor specified
    if (!vendor.empty()) {
        std::unordered_map<std::string, VendorEntry>::iterator it = m_vendors.find(std::string(vendor));
        if (it != m_vendors.end()) {
            session->setProtocolHandler(it->second.phCreator());
        }
    }

    return session;
}

IoContextPool& NetFactory::ioPool()
{
    if (!m_initialized)
        init();
    return *m_ioPool;
}

void NetFactory::setMetrics(std::shared_ptr<IMetrics> metrics)
{
    m_metrics = std::move(metrics);
}

} // namespace tkn
