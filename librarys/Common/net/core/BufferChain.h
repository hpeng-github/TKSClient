/**
 *  BufferChain.h — zero-copy reference-counted buffer chain
 *
 *  Data passes through framer → codec → handler layers without copying.
 *  Each segment holds a shared_ptr to the underlying buffer.
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_BUFFERCHAIN_H__
#define __TKN_NET_BUFFERCHAIN_H__

#include "core/NetDefs.h"

#include <memory>
#include <vector>
#include <cstddef>
#include <cstring>

namespace tkn {

class DLL_TRANS_NET BufferChain {
public:
    BufferChain()
        : m_totalSize(0)
    {}

    /// Append a shared buffer segment (zero-copy)
    void append(std::shared_ptr<const Byte[]> data, std::size_t size) {
        if (size == 0)
            return;
        m_segments.push_back({std::move(data), 0, size});
        m_totalSize += size;
    }

    /// Append a copy (when data ownership can't be shared)
    void appendCopy(ByteSpan span) {
        if (span.empty())
            return;
        std::shared_ptr<Byte[]> buf = std::make_shared<Byte[]>(span.size());
        std::memcpy(buf.get(), span.data(), span.size());
        append(std::move(buf), span.size());
    }

    /// Append raw pointer (copies data into a shared buffer)
    void appendOwned(const Byte* data, std::size_t size) {
        if (size == 0) return;
        std::shared_ptr<Byte[]> buf = std::make_shared<Byte[]>(size);
        std::memcpy(buf.get(), data, size);
        std::shared_ptr<const Byte[]> constBuf = std::shared_ptr<const Byte[]>(std::move(buf));
        m_segments.push_back({std::move(constBuf), 0, size});
        m_totalSize += size;
    }

    /// Total bytes in chain
    std::size_t size() const noexcept { return m_totalSize; }

    bool empty() const noexcept { return m_totalSize == 0; }

    /// If chain is a single contiguous segment, return zero-copy span
    std::optional<ByteSpan> contiguous() const {
        if (m_segments.size() == 1) {
            const Segment& s = m_segments[0];
            return ByteSpan{s.data.get() + s.offset, s.size};
        }
        return std::nullopt;
    }

    /// Flatten to a contiguous buffer (copies if multi-segment)
    ByteVec flatten() const {
        ByteVec result;
        result.reserve(m_totalSize);
        for (const Segment& s : m_segments) {
            const Byte* p = s.data.get() + s.offset;
            result.insert(result.end(), p, p + s.size);
        }
        return result;
    }

    /// Consume first n bytes (advances segment offsets, drops empty segments)
    void consume(std::size_t n) {
        while (n > 0 && !m_segments.empty()) {
            Segment& s = m_segments.front();
            if (n < s.size) {
                s.offset += n;
                s.size -= n;
                m_totalSize -= n;
                n = 0;
            } else {
                n -= s.size;
                m_totalSize -= s.size;
                m_segments.erase(m_segments.begin());
            }
        }
    }

    /// Clear all segments
    void clear() {
        m_segments.clear();
        m_totalSize = 0;
    }

private:
    struct Segment {
        std::shared_ptr<const Byte[]> data;
        std::size_t offset;
        std::size_t size;
    };
    std::vector<Segment> m_segments;
    std::size_t m_totalSize;
};

} // namespace tkn

#endif // __TKN_NET_BUFFERCHAIN_H__
