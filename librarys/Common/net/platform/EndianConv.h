/**
 *  EndianConv.h — byte-order conversion utilities
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_ENDIANCONV_H__
#define __TKN_NET_ENDIANCONV_H__

#include <cstdint>
#include <cstring>

namespace tkn {

// Host ↔ Network (big-endian) conversions

inline std::uint16_t hostToNet16(std::uint16_t v) {
    return (v >> 8) | (v << 8);
}

inline std::uint32_t hostToNet32(std::uint32_t v) {
    return ((v & 0x000000FF) << 24) |
           ((v & 0x0000FF00) << 8)  |
           ((v & 0x00FF0000) >> 8)  |
           ((v & 0xFF000000) >> 24);
}

inline std::uint16_t netToHost16(std::uint16_t v) { return hostToNet16(v); }
inline std::uint32_t netToHost32(std::uint32_t v) { return hostToNet32(v); }

// Read / write little-endian (Xt protocol uses LE on wire for some fields)

inline std::uint16_t readLE16(const void* p) {
    std::uint16_t v;
    std::memcpy(&v, p, 2);
#if defined(_BIG_ENDIAN) || (defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
    return (v >> 8) | (v << 8);
#else
    return v;
#endif
}

inline std::uint32_t readLE32(const void* p) {
    std::uint32_t v;
    std::memcpy(&v, p, 4);
#if defined(_BIG_ENDIAN) || (defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
    return hostToNet32(v);
#else
    return v;
#endif
}

inline void writeLE16(void* p, std::uint16_t v) {
#if defined(_BIG_ENDIAN) || (defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
    v = (v >> 8) | (v << 8);
#endif
    std::memcpy(p, &v, 2);
}

inline void writeLE32(void* p, std::uint32_t v) {
#if defined(_BIG_ENDIAN) || (defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
    v = hostToNet32(v);
#endif
    std::memcpy(p, &v, 4);
}

} // namespace tkn

#endif // __TKN_NET_ENDIANCONV_H__
