/**
 *  ConnectionPool.cpp
 *
 *  @since  2026-11-16
 */
#include "stdafx_3rd.h"
#include "declspec_3rd.hpp"
#include "transport/ConnectionPool.h"

#include "core/IoContextPool.h"
#include "transport/TcpSession.h"
#include "protocol/IProtocolHandler.h"

#include <boost/asio.hpp>

namespace tkn {

ConnectionPool::ConnectionPool(IoContextPool& pool, std::size_t maxSize)
    : m_pool(pool)
    , m_maxSize(maxSize)
    , m_healthTimer(pool.getMain())
{
}

ConnectionPool::~ConnectionPool()
{
    shutdown();
}

void ConnectionPool::setProtocolHandlerCreator(ProtocolHandlerCreator creator)
{
    m_phCreator = std::move(creator);
}

boost::asio::awaitable<std::shared_ptr<TcpSession> > ConnectionPool::acquire(
    std::string_view host,
    r_uint16 port,
    SessionConfig config)
{
    std::string key = makeKey(host, port);

    // Try to reuse an idle connection
    {
        std::unique_lock<std::shared_mutex> lk(m_mutex);
        std::unordered_map<std::string, PoolEntry>::iterator it = m_pools.find(key);
        if (it != m_pools.end() && !it->second.idle.empty()) {
            TcpSession::Ptr session = it->second.idle.back();
            it->second.idle.pop_back();
            it->second.activeCount++;
            if (session->isConnected()) {
                co_return session;
            }
            // Dead connection — discard and continue to create new
            it->second.activeCount--;
        }
    }

    // Create new connection
    TcpSession::Ptr session = co_await TcpSession::connect(m_pool.getMain(), m_pool,
        host, port, std::move(config));

    // Inject protocol handler
    if (m_phCreator)
        session->setProtocolHandler(m_phCreator());

    {
        std::unique_lock<std::shared_mutex> lk(m_mutex);
        m_pools[key].activeCount++;
    }

    co_return session;
}

void ConnectionPool::release(std::shared_ptr<TcpSession> session,
                             std::string_view host,
                             r_uint16 port)
{
    if (!session || !session->isConnected())
        return;

    std::string key = makeKey(host, port);

    std::unique_lock<std::shared_mutex> lk(m_mutex);
    PoolEntry& entry = m_pools[key];

    if (entry.idle.size() >= m_maxSize) {
        // Pool full — close connection
        entry.activeCount--;
        lk.unlock();
        session->stop();
        return;
    }

    entry.activeCount--;
    entry.idle.push_back(std::move(session));
}

void ConnectionPool::startHealthCheck(std::chrono::seconds interval)
{
    if (m_healthCheckRunning)
        return;
    m_healthCheckRunning = true;
    m_healthCheckInterval = interval;

    m_healthTimer.expires_from_now(interval);
    doHealthCheck();
}

void ConnectionPool::doHealthCheck()
{
    m_healthTimer.async_wait([this](const boost::system::error_code& ec) {
        if (ec || !m_healthCheckRunning)
            return;

        // Remove dead idle connections
        std::unique_lock<std::shared_mutex> lk(m_mutex);
        for (std::pair<const std::string, PoolEntry>& kv : m_pools) {
            PoolEntry& entry = kv.second;
            std::vector<TcpSession::Ptr>& idle = entry.idle;
            idle.erase(
                std::remove_if(idle.begin(), idle.end(),
                    [](const std::shared_ptr<TcpSession>& s) {
                        if (!s->isConnected()) {
                            s->stop();
                            return true;
                        }
                        return false;
                    }),
                idle.end());
        }
        lk.unlock();

        // Schedule next check
        m_healthTimer.expires_from_now(m_healthCheckInterval);
        doHealthCheck();
    });
}

void ConnectionPool::shutdown()
{
    m_healthCheckRunning = false;
    boost::system::error_code ec;
    m_healthTimer.cancel(ec);

    std::unique_lock<std::shared_mutex> lk(m_mutex);
    for (std::pair<const std::string, PoolEntry>& kv : m_pools) {
        PoolEntry& entry = kv.second;
        for (TcpSession::Ptr& s : entry.idle)
            s->stop();
        entry.idle.clear();
        entry.activeCount = 0;
    }
    m_pools.clear();
}

} // namespace tkn
