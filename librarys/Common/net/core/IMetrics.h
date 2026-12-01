/**
 *  IMetrics.h — pluggable metrics interface
 *
 *  Application can inject custom implementation (Prometheus, spdlog, etc.)
 *  Default NullMetrics does nothing.
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_IMETRICS_H__
#define __TKN_NET_IMETRICS_H__

#include "core/NetDefs.h"

#include <chrono>
#include <string_view>
#include <cstdint>
#include <system_error>

namespace tkn {

class DLL_TRANS_NET IMetrics {
public:
    virtual ~IMetrics() = default;

    virtual void onConnect(std::string_view endpoint) { (void)endpoint; }
    virtual void onDisconnect(std::string_view endpoint, std::error_code ec) { (void)endpoint; (void)ec; }
    virtual void onBytesSent(std::string_view endpoint, std::size_t n) { (void)endpoint; (void)n; }
    virtual void onBytesRecv(std::string_view endpoint, std::size_t n) { (void)endpoint; (void)n; }
    virtual void onRpcLatency(std::uint16_t cmd, std::chrono::microseconds latency) { (void)cmd; (void)latency; }
};

class NullMetrics : public IMetrics {};

} // namespace tkn

#endif // __TKN_NET_IMETRICS_H__
