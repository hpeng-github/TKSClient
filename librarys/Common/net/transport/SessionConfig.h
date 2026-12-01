/**
 *  SessionConfig.h — configuration structures for sessions, servers, clients
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_SESSIONCONFIG_H__
#define __TKN_NET_SESSIONCONFIG_H__

#include "core/NetDefs.h"

#include <chrono>
#include <string>
#include <vector>
#include <optional>
#include <cstdint>
#include <cstddef>

namespace tkn {

/// Send backpressure policy
enum class SendPolicy {
    Block,       ///< Suspend coroutine when buffer exceeds high watermark
    DropOldest,  ///< Drop oldest queued message
    Reject,      ///< Immediately return error
    Notify,      ///< Callback notifies application to slow down
};

/// Session-level configuration
struct SessionConfig {
    std::chrono::seconds keepaliveInterval{5};
    std::chrono::seconds timeout{45};
    bool                 noDelay{true};
    int                  sendBufferSize{-1};  ///< -1 = system default
    int                  recvBufferSize{-1};

    // Backpressure
    SendPolicy           sendPolicy{SendPolicy::Block};
    std::size_t          sendHighWatermark{4 * 1024 * 1024};  ///< 4 MB
    std::size_t          sendLowWatermark{1 * 1024 * 1024};   ///< 1 MB (resume threshold)
};

/// Server configuration
struct ServerConfig {
    std::uint16_t       port{0};
    std::size_t         backlog{128};
    bool                dualStack{true};     ///< IPv4 + IPv6
    std::string         bindAddress;         ///< empty = all interfaces
    SessionConfig       sessionDefaults;
};

/// Client endpoint for failover list
struct ClientEndpoint {
    std::string         host;
    std::uint16_t       port{0};
};

/// Proxy configuration
enum class ProxyType { None, Http, Socks4, Socks5 };

struct ProxyConfig {
    ProxyType           type{ProxyType::None};
    std::string         host;
    std::uint16_t       port{0};
    std::string         username;
    std::string         password;
};

/// Client configuration
struct ClientConfig {
    std::vector<ClientEndpoint>   serverList;     ///< failover list
    SessionConfig                 session;
    std::optional<ProxyConfig>    proxy;
    bool                          autoReconnect{true};
};

} // namespace tkn

#endif // __TKN_NET_SESSIONCONFIG_H__
