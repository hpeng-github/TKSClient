/**
 *  SocketOps.h — platform-specific socket operations
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_SOCKETOPS_H__
#define __TKN_NET_SOCKETOPS_H__

#include <chrono>
#include <string>
#include <cstdint>
#include <system_error>

namespace boost::asio::ip { class tcp; }
namespace boost::asio { class io_context; }

namespace tkn::socket_ops {

/// Set TCP keepalive with interval (cross-platform)
void setKeepAlive(boost::asio::ip::tcp::socket::native_handle_type fd,
                  std::chrono::seconds interval,
                  std::error_code& ec);

/// Set TCP_NODELAY (disable Nagle)
void setNoDelay(boost::asio::ip::tcp::socket::native_handle_type fd,
                bool on,
                std::error_code& ec);

/// Set SO_REUSEADDR
void setReuseAddr(boost::asio::ip::tcp::socket::native_handle_type fd,
                  bool on,
                  std::error_code& ec);

/// Get local IP and port as "ip:port" string
std::string getLocalEndpoint(boost::asio::ip::tcp::socket::native_handle_type fd,
                             std::error_code& ec);

/// Get remote IP and port as "ip:port" string
std::string getRemoteEndpoint(boost::asio::ip::tcp::socket::native_handle_type fd,
                              std::error_code& ec);

/// Set send buffer size
void setSendBufferSize(boost::asio::ip::tcp::socket::native_handle_type fd,
                       r_int32 size,
                       std::error_code& ec);

/// Set recv buffer size
void setRecvBufferSize(boost::asio::ip::tcp::socket::native_handle_type fd,
                       r_int32 size,
                       std::error_code& ec);

} // namespace tkn::socket_ops

#endif // __TKN_NET_SOCKETOPS_H__
