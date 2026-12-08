/**
 *  ConnectionPool.h — client-side connection pool with reuse
 *
 *  Reduces connection setup overhead for high-throughput scenarios.
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_CONNECTIONPOOL_H__
#define __TKN_NET_CONNECTIONPOOL_H__

#include "platform/NetCommon.h"
#include "core/NetDefs.h"
#include "transport/SessionConfig.h"
#include "transport/TcpSession.h"

#include <boost/asio.hpp>
#include <boost/asio/steady_timer.hpp>

#include <memory>
#include <vector>
#include <string>
#include <unordered_map>
#include <shared_mutex>
#include <chrono>

namespace tkn {

class IoContextPool;
class IProtocolHandler;

class DLL_TRANS_NET ConnectionPool {
public:
    using Ptr = std::shared_ptr<ConnectionPool>;
    using ProtocolHandlerCreator = std::function<std::unique_ptr<IProtocolHandler>()>;

    ConnectionPool(IoContextPool& pool, std::size_t maxSize = 32);
    ~ConnectionPool();

    /// Acquire a connection (reuse idle or create new)
    boost::asio::awaitable<std::shared_ptr<TcpSession> > acquire(
        std::string_view host,
        r_uint16 port,
        SessionConfig config = {});

    /// Release a connection back to the pool
    void release(std::shared_ptr<TcpSession> session,
                 std::string_view host,
                 r_uint16 port);

    /// Set protocol handler creator for new connections
    void setProtocolHandlerCreator(ProtocolHandlerCreator creator);

    /// Start periodic health check for idle connections
    void startHealthCheck(std::chrono::seconds interval = std::chrono::seconds(30));

    /// Stop health check and close all idle connections
    void shutdown();

private:
    void doHealthCheck();

    struct PoolEntry {
        std::vector<std::shared_ptr<TcpSession> > idle;
        std::size_t activeCount{0};
    };

    static std::string makeKey(std::string_view host, r_uint16 port) {
        return std::string(host) + ":" + std::to_string(port);
    }

    IoContextPool&  m_pool;
    std::size_t     m_maxSize;
    std::unordered_map<std::string, PoolEntry> m_pools;
    std::shared_mutex m_mutex;
    ProtocolHandlerCreator m_phCreator;
    boost::asio::steady_timer m_healthTimer;
    std::chrono::seconds m_healthCheckInterval{30};
    bool m_healthCheckRunning{false};
};

} // namespace tkn

#endif // __TKN_NET_CONNECTIONPOOL_H__
