/**
 *  XtRpcConfig.h — Xt RPC configuration
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_XT_XTRPCCONFIG_H__
#define __TKN_NET_XT_XTRPCCONFIG_H__

#include "NetDefs.h"
#include "SessionConfig.h"
#include "XtPackageHeader.h"

#include <string>
#include <chrono>
#include <vector>

namespace tkn::xt {

struct XtRpcConfig {
    // Server list for failover
    std::vector<ClientEndpoint>    serverList;
    std::string                     user;
    std::string                     password;

    // Protocol options
    XtCompressMethod                compress{XtCompressMethod::Zstd};
    XtEncryptMethod                 encrypt{XtEncryptMethod::None};
    r_int32                             zstdLevel{3};  ///< 1=fast .. 22=max

    // Timing
    std::chrono::seconds            requestTimeout{30};
    std::chrono::seconds            keepaliveInterval{5};
    bool                            autoReconnect{true};

    // Session config
    SessionConfig                   sessionConfig;
};

} // namespace tkn::xt

#endif // __TKN_NET_XT_XTRPCCONFIG_H__
