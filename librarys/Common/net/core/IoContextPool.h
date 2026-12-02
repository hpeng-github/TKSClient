/**
 *  IoContextPool.h — io_context thread pool (replaces old RPCEngine multi-io_service)
 *
 *  Uses std::jthread + executor_work_guard for RAII thread lifecycle.
 *  Round-robin io_context distribution across connections.
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_IOCONTEXTPOOL_H__
#define __TKN_NET_IOCONTEXTPOOL_H__

#include "platform/NetCommon.h"
#include "core/NetDefs.h"

#include <vector>
#include <memory>
#include <thread>
#include <atomic>
#include <mutex>

namespace boost::asio {
    class io_context;
}

namespace tkn {

class DLL_TRANS_NET IoContextPool {
public:
    explicit IoContextPool(std::size_t poolSize);
    ~IoContextPool();

    IoContextPool(const IoContextPool&) = delete;
    IoContextPool& operator=(const IoContextPool&) = delete;

    /// Start all worker threads
    void start();

    /// Stop all threads and drain io_contexts
    void stop();

    /// Graceful shutdown: stop accepting → drain sends → close → stop threads
    void shutdown(std::chrono::seconds drainTimeout = std::chrono::seconds(5));

    /// Round-robin get next io_context
    boost::asio::io_context& getNext();

    /// Get the first io_context (main / dispatch)
    boost::asio::io_context& getMain();

    /// Pool size
    std::size_t size() const noexcept { return m_contexts.size(); }

    /// Running state
    bool isRunning() const noexcept { return m_running.load(); }

private:
    struct ContextWork;
    std::vector<std::unique_ptr<ContextWork> > m_contexts;
    std::atomic<std::size_t> m_nextIndex{0};
    std::atomic<bool>        m_running{false};
    std::mutex               m_mutex;
};

} // namespace tkn

#endif // __TKN_NET_IOCONTEXTPOOL_H__
