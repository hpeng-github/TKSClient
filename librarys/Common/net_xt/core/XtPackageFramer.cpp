#include "stdafx_3rd.h"
/**
 *  XtPackageFramer.cpp
 *
 *  @since  2026-11-16
 */
#include "stdafx_3rd.h"
#include "declspec_3rd.hpp"
#include "XtPackageFramer.h"

#include <cstring>
#include <algorithm>

namespace tkn::xt {

void XtPackageFramer::feed(ByteSpan data)
{
    if (data.empty())
        return;

    // Compact buffer: move unconsumed data to front.
    // Only compact when consumed portion is significant to avoid O(n^2) on small feeds.
    if (m_consumePos > 0 && (m_consumePos >= 1024 || m_consumePos * 2 >= m_buffer.size())) {
        if (m_consumePos < m_buffer.size()) {
            std::memmove(m_buffer.data(),
                         m_buffer.data() + m_consumePos,
                         m_buffer.size() - m_consumePos);
            m_buffer.resize(m_buffer.size() - m_consumePos);
        } else {
            m_buffer.clear();
        }
        m_consumePos = 0;
    }

    // Append new data
    m_buffer.insert(m_buffer.end(), data.begin(), data.end());
}

std::optional<XtRawFrame> XtPackageFramer::nextFrame()
{
    std::size_t remaining = m_buffer.size() - m_consumePos;

    // Need at least header length
    if (remaining < kXtHeaderLength)
        return std::nullopt;

    // Peek header (don't consume yet)
    Byte* headerBuf = m_buffer.data() + m_consumePos;
    XtPackageHeader header = XtPackageHeader::deserialize(headerBuf);

    // Validate total length (must include at least the header)
    if (header.length < kXtHeaderLength || header.length > 64 * 1024 * 1024) {
        // Invalid: reset framer
        reset();
        return std::nullopt;
    }

    // Check if full package is available (length is total: header + payload)
    if (remaining < header.length)
        return std::nullopt;

    // Extract payload (length - header)
    std::size_t payloadLen = header.length - kXtHeaderLength;
    ByteSpan payload(m_buffer.data() + m_consumePos + kXtHeaderLength,
                     payloadLen);
    m_consumePos += header.length;

    return XtRawFrame{header, payload};
}

void XtPackageFramer::reset()
{
    m_buffer.clear();
    m_consumePos = 0;
}

} // namespace tkn::xt
