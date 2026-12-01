/**
 *  NetFactory.h — unified entry point with vendor registration
 *
 *  Application flow:
 *    tkn::NetFactory::instance().init(8);
 *    tkn::xt::registerVendor();   // register Xt protocol
 *    std::shared_ptr<TcpSession> client = tkn::NetFactory::instance().createClient("Xt");
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_NETFACTORY_H__
#define __TKN_NET_NETFACTORY_H__

#include "platform/NetCommon.h"
#include "core/NetDefs.h"
#include "transport/SessionConfig.h"
#include "protocol/IProtocolHandler.h"
#include "rpc/IRpcDispatcher.h"

#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <functional>

namespace tkn {

class IoContextPool;
class TcpServer;
class TcpSession;
class IProtocolHandler;
class IRpcDispatcher;
class IMetrics;

class DLL_TRANS_NET NetFactory {
public:
    static NetFactory& instance();

    /// Initialize the I/O thread pool
    /// @param ioThreads Number of I/O worker threads (0 = hardware_concurrency)
    void init(std::size_t ioThreads = 0);

    /// Shutdown everything
    void shutdown();

    // ── Vendor registration ────────────────────────────────

    /// Register a vendor protocol
    /// @param vendorId e.g. "Xt", "Other"
    /// @param phCreator Creates IProtocolHandler for each new session
    /// @param rdCreator Creates IRpcDispatcher for RPC dispatch
    void registerVendor(std::string_view vendorId,
                        ProtocolHandlerCreator phCreator,
                        RpcDispatcherCreator rdCreator);

    // ── Server creation ────────────────────────────────────

    /// Create a TCP server bound to the given port
    /// @param vendorId Vendor protocol to use (empty = raw mode)
    std::shared_ptr<TcpServer> createServer(const ServerConfig& config,
                                            std::string_view vendor = "");

    // ── Client creation ────────────────────────────────────

    /// Create a TCP client session (not yet connected)
    std::shared_ptr<TcpSession> createClient(SessionConfig config = {},
                                             std::string_view vendor = "");

    // ── Accessors ──────────────────────────────────────────

    IoContextPool& ioPool();
    void setMetrics(std::shared_ptr<IMetrics> metrics);

private:
    NetFactory();
    ~NetFactory();
    NetFactory(const NetFactory&) = delete;
    NetFactory& operator=(const NetFactory&) = delete;

    struct VendorEntry {
        ProtocolHandlerCreator phCreator;
        RpcDispatcherCreator   rdCreator;
    };

    std::unique_ptr<IoContextPool> m_ioPool;
    std::unordered_map<std::string, VendorEntry> m_vendors;
    std::shared_ptr<IMetrics> m_metrics;
    bool m_initialized{false};
};

} // namespace tkn

#endif // __TKN_NET_NETFACTORY_H__
