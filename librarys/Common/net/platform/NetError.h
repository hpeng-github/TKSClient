/**
 *  NetError.h — unified net error codes
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_NETERROR_H__
#define __TKN_NET_NETERROR_H__

#include <system_error>
#include <string>

namespace tkn {

enum class NetErrc {
    Ok = 0,
    NotConnected,
    ConnectionReset,
    ConnectionTimeout,
    ConnectionRefused,
    HostUnreachable,
    DnsResolutionFailed,
    SendBufferFull,
    SendFailed,
    RecvFailed,
    InvalidPackage,
    PackageTooLarge,
    DecompressFailed,
    DecryptFailed,
    HandshakeFailed,
    ProxyAuthFailed,
    ProxyConnectFailed,
    SessionClosed,
    OperationAborted,
    UnknownError,
};

class NetErrorCategory : public std::error_category {
public:
    const char* name() const noexcept override {
        return "tkn::net";
    }

    std::string message(r_int32 ev) const override {
        switch (static_cast<NetErrc>(ev)) {
            case NetErrc::Ok:                   return "success";
            case NetErrc::NotConnected:         return "not connected";
            case NetErrc::ConnectionReset:      return "connection reset by peer";
            case NetErrc::ConnectionTimeout:    return "connection timed out";
            case NetErrc::ConnectionRefused:    return "connection refused";
            case NetErrc::HostUnreachable:      return "host unreachable";
            case NetErrc::DnsResolutionFailed:  return "DNS resolution failed";
            case NetErrc::SendBufferFull:       return "send buffer full (backpressure)";
            case NetErrc::SendFailed:           return "send failed";
            case NetErrc::RecvFailed:           return "recv failed";
            case NetErrc::InvalidPackage:       return "invalid package format";
            case NetErrc::PackageTooLarge:      return "package exceeds size limit";
            case NetErrc::DecompressFailed:     return "decompression failed";
            case NetErrc::DecryptFailed:        return "decryption failed";
            case NetErrc::HandshakeFailed:      return "handshake failed";
            case NetErrc::ProxyAuthFailed:      return "proxy authentication failed";
            case NetErrc::ProxyConnectFailed:   return "proxy connect failed";
            case NetErrc::SessionClosed:        return "session closed";
            case NetErrc::OperationAborted:     return "operation aborted";
            default:                            return "unknown net error";
        }
    }
};

inline const NetErrorCategory& netErrorCategory() {
    static NetErrorCategory s_cat;
    return s_cat;
}

inline std::error_code make_error_code(NetErrc e) {
    return std::error_code(static_cast<r_int32>(e), netErrorCategory());
}

} // namespace tkn

namespace std {
    template<>
    struct is_error_code_enum<tkn::NetErrc> : true_type {};
}

#endif // __TKN_NET_NETERROR_H__
