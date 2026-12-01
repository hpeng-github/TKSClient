/**
 *  XtPackageFramer.h — Xt protocol streaming framer
 *
 *  Implements the framing portion of IProtocolHandler.
 *  Splits raw byte stream into complete Xt packages (header + payload).
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_XT_XTPACKAGEFRAMER_H__
#define __TKN_NET_XT_XTPACKAGEFRAMER_H__

#include "NetCommon.h"
#include "NetDefs.h"
#include "XtPackageHeader.h"

#include <vector>
#include <optional>
#include <cstddef>

namespace tkn::xt {

struct XtRawFrame {
    XtPackageHeader  header;
    ByteSpan         payload;     ///< points into internal buffer
};

class DLL_TRANS_NET_XT XtPackageFramer {
public:
    /// Feed raw received bytes
    void feed(ByteSpan data);

    /// Extract next complete frame, or nullopt if incomplete
    std::optional<XtRawFrame> nextFrame();

    /// Reset internal state
    void reset();

    /// Bytes currently buffered
    std::size_t bufferedBytes() const noexcept { return m_buffer.size() - m_consumePos; }

private:
    std::vector<Byte> m_buffer;
    std::size_t       m_consumePos{0};
};

} // namespace tkn::xt

#endif // __TKN_NET_XT_XTPACKAGEFRAMER_H__
