/**
 *  NetDefs.h — common type definitions for the net library
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_NETDEFS_H__
#define __TKN_NET_NETDEFS_H__

#include "platform/NetCommon.h"
#include "platform/NetError.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
#include <memory>
#include <functional>
#include <chrono>
#include <span>
#include <optional>
#include <atomic>
#include <cstddef>

namespace boost::asio {
    class io_context;
}

namespace tkn {

using Byte     = std::byte;
using ByteSpan = std::span<const std::byte>;
using ByteVec  = std::vector<std::byte>;

// Convenience: create ByteSpan from arbitrary data
template<typename T>
inline ByteSpan toByteSpan(const T* data, std::size_t count) {
    return std::as_bytes(std::span{data, count});
}

inline ByteSpan toByteSpan(std::string_view sv) {
    return {reinterpret_cast<const Byte*>(sv.data()), sv.size()};
}

inline ByteVec toByteVec(std::string_view sv) {
    const Byte* p = reinterpret_cast<const Byte*>(sv.data());
    return {p, p + sv.size()};
}

} // namespace tkn

#endif // __TKN_NET_NETDEFS_H__
