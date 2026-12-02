/**
 *  DecodedMessage.h — generic message structures for protocol layer
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_DECODEDMESSAGE_H__
#define __TKN_NET_DECODEDMESSAGE_H__

#include "core/NetDefs.h"

#include <cstdint>
#include <vector>
#include <any>

namespace tkn {

/// A decoded inbound message (after framing + decompress + decrypt)
struct DecodedMessage {
    r_uint16            cmd{0};       ///< command id
    r_uint32            seq{0};       ///< sequence number
    ByteVec             payload;      ///< decoded payload bytes
    std::any            extension;    ///< vendor-specific metadata

    // Convenience accessors for extension
    template<typename T>
    T& ext() { return std::any_cast<T&>(extension); }

    template<typename T>
    const T* extPtr() const {
        return std::any_cast<T>(&extension);
    }
};

/// An outbound message to be encoded
struct OutboundMessage {
    r_uint16            cmd{0};
    r_uint32            seq{0};
    ByteSpan            payload;      ///< payload data (caller owns lifetime)
};

} // namespace tkn

#endif // __TKN_NET_DECODEDMESSAGE_H__
