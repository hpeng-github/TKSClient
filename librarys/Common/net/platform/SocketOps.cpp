/**
 *  SocketOps.cpp — platform-specific socket operations
 *
 *  @since  2026-11-16
 */
#include "stdafx_3rd.h"
#include "declspec_3rd.hpp"
#include "platform/SocketOps.h"

#include <boost/asio.hpp>

#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #include <mstcpip.h>
    #pragma comment(lib, "ws2_32.lib")
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <netinet/tcp.h>
    #include <arpa/inet.h>
    #include <unistd.h>
#endif

namespace tkn::socket_ops {

void setKeepAlive(boost::asio::ip::tcp::socket::native_handle_type fd,
                  std::chrono::seconds interval,
                  std::error_code& ec)
{
    ec.clear();
#ifdef _WIN32
    DWORD bytes = 0;
    tcp_keepalive ka;
    ka.onoff = TRUE;
    ka.keepalivetime = static_cast<DWORD>(interval.count() * 1000);
    ka.keepaliveinterval = static_cast<DWORD>(interval.count() * 1000);
    if (WSAIoctl(fd, SIO_KEEPALIVE_VALS, &ka, sizeof(ka), nullptr, 0, &bytes, nullptr, nullptr) == SOCKET_ERROR)
        ec = std::error_code(WSAGetLastError(), std::system_category());
#else
    r_int32 val = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_KEEPALIVE, &val, sizeof(val)) < 0) {
        ec = std::error_code(errno, std::system_category());
        return;
    }
    val = static_cast<r_int32>(interval.count());
    setsockopt(fd, IPPROTO_TCP, TCP_KEEPIDLE, &val, sizeof(val));
    setsockopt(fd, IPPROTO_TCP, TCP_KEEPINTVL, &val, sizeof(val));
    val = 3;
    setsockopt(fd, IPPROTO_TCP, TCP_KEEPCNT, &val, sizeof(val));
#endif
}

void setNoDelay(boost::asio::ip::tcp::socket::native_handle_type fd,
                bool on,
                std::error_code& ec)
{
    ec.clear();
    r_int32 val = on ? 1 : 0;
    if (setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<char*>(&val), sizeof(val)) < 0)
        ec = std::error_code(
#ifdef _WIN32
            WSAGetLastError(),
#else
            errno,
#endif
            std::system_category());
}

void setReuseAddr(boost::asio::ip::tcp::socket::native_handle_type fd,
                  bool on,
                  std::error_code& ec)
{
    ec.clear();
    r_int32 val = on ? 1 : 0;
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<char*>(&val), sizeof(val)) < 0)
        ec = std::error_code(
#ifdef _WIN32
            WSAGetLastError(),
#else
            errno,
#endif
            std::system_category());
}

std::string getLocalEndpoint(boost::asio::ip::tcp::socket::native_handle_type fd,
                             std::error_code& ec)
{
    ec.clear();
#ifdef _WIN32
    sockaddr_storage addr;
    r_int32 nLen = sizeof(addr);
    if (getsockname(fd, reinterpret_cast<sockaddr*>(&addr), &nLen) == SOCKET_ERROR) {
        ec = std::error_code(WSAGetLastError(), std::system_category());
        return {};
    }
#else
    sockaddr_storage addr;
    socklen_t len = sizeof(addr);
    if (getsockname(fd, reinterpret_cast<sockaddr*>(&addr), &len) < 0) {
        ec = std::error_code(errno, std::system_category());
        return {};
    }
#endif
    char buf[INET6_ADDRSTRLEN];
    r_uint16 port = 0;
    if (addr.ss_family == AF_INET) {
        sockaddr_in* sin = reinterpret_cast<sockaddr_in*>(&addr);
        inet_ntop(AF_INET, &sin->sin_addr, buf, sizeof(buf));
        port = ntohs(sin->sin_port);
    } else {
        sockaddr_in6* sin6 = reinterpret_cast<sockaddr_in6*>(&addr);
        inet_ntop(AF_INET6, &sin6->sin6_addr, buf, sizeof(buf));
        port = ntohs(sin6->sin6_port);
    }
    return std::string(buf) + ":" + std::to_string(port);
}

std::string getRemoteEndpoint(boost::asio::ip::tcp::socket::native_handle_type fd,
                              std::error_code& ec)
{
    ec.clear();
#ifdef _WIN32
    sockaddr_storage addr;
    r_int32 nLen = sizeof(addr);
    if (getpeername(fd, reinterpret_cast<sockaddr*>(&addr), &nLen) == SOCKET_ERROR) {
        ec = std::error_code(WSAGetLastError(), std::system_category());
        return {};
    }
#else
    sockaddr_storage addr;
    socklen_t len = sizeof(addr);
    if (getpeername(fd, reinterpret_cast<sockaddr*>(&addr), &len) < 0) {
        ec = std::error_code(errno, std::system_category());
        return {};
    }
#endif
    char buf[INET6_ADDRSTRLEN];
    r_uint16 port = 0;
    if (addr.ss_family == AF_INET) {
        sockaddr_in* sin = reinterpret_cast<sockaddr_in*>(&addr);
        inet_ntop(AF_INET, &sin->sin_addr, buf, sizeof(buf));
        port = ntohs(sin->sin_port);
    } else {
        sockaddr_in6* sin6 = reinterpret_cast<sockaddr_in6*>(&addr);
        inet_ntop(AF_INET6, &sin6->sin6_addr, buf, sizeof(buf));
        port = ntohs(sin6->sin6_port);
    }
    return std::string(buf) + ":" + std::to_string(port);
}

void setSendBufferSize(boost::asio::ip::tcp::socket::native_handle_type fd,
                       r_int32 size,
                       std::error_code& ec)
{
    ec.clear();
    if (setsockopt(fd, SOL_SOCKET, SO_SNDBUF, reinterpret_cast<char*>(&size), sizeof(size)) < 0)
        ec = std::error_code(
#ifdef _WIN32
            WSAGetLastError(),
#else
            errno,
#endif
            std::system_category());
}

void setRecvBufferSize(boost::asio::ip::tcp::socket::native_handle_type fd,
                       r_int32 size,
                       std::error_code& ec)
{
    ec.clear();
    if (setsockopt(fd, SOL_SOCKET, SO_RCVBUF, reinterpret_cast<char*>(&size), sizeof(size)) < 0)
        ec = std::error_code(
#ifdef _WIN32
            WSAGetLastError(),
#else
            errno,
#endif
            std::system_category());
}

} // namespace tkn::socket_ops
