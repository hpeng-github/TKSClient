/**
 *  IoContextPool.cpp
 *
 *  @since  2026-11-16
 */
#include "stdafx_3rd.h"
#include "declspec_3rd.hpp"
#include "core/IoContextPool.h"

#include <boost/asio.hpp>
#include <boost/asio/steady_timer.hpp>

namespace tkn {

struct IoContextPool::ContextWork {
    std::unique_ptr<boost::asio::io_context> io;
    std::unique_ptr<boost::asio::executor_work_guard<
        boost::asio::io_context::executor_type> > work;
    std::jthread thread;

    ContextWork() {
        io = std::make_unique<boost::asio::io_context>();
        work = std::make_unique<
            boost::asio::executor_work_guard<boost::asio::io_context::executor_type> >(
                boost::asio::make_work_guard(*io));
    }
};

IoContextPool::IoContextPool(std::size_t poolSize) {
    if (poolSize == 0)
        poolSize = std::thread::hardware_concurrency();
    m_contexts.reserve(poolSize);
    for (std::size_t i = 0; i < poolSize; ++i)
        m_contexts.emplace_back(std::make_unique<ContextWork>());
}

IoContextPool::~IoContextPool() {
    stop();
}

void IoContextPool::start() {
    std::lock_guard<std::mutex> lk(m_mutex);
    if (m_running.load())
        return;
    m_running.store(true);

    for (std::unique_ptr<ContextWork>& cw : m_contexts) {
        cw->thread = std::jthread([io = cw->io.get()](std::stop_token st) {
            // Run io_context::run() until stopped
            while (!st.stop_requested()) {
                io->run();
                // If run() returns (no more work), restart it
                if (st.stop_requested())
                    break;
                io->restart();
            }
        });
    }
}

void IoContextPool::stop() {
    std::lock_guard<std::mutex> lk(m_mutex);
    if (!m_running.load())
        return;
    m_running.store(false);

    for (std::unique_ptr<ContextWork>& cw : m_contexts) {
        cw->work.reset();        // release work guard → io_context can drain
        cw->io->stop();          // stop the run loop
        if (cw->thread.joinable())
            cw->thread.request_stop();
    }
    // jthread destructor joins automatically, but we need to ensure they finish
    for (std::unique_ptr<ContextWork>& cw : m_contexts) {
        if (cw->thread.joinable())
            cw->thread.join();
    }
}

void IoContextPool::shutdown(std::chrono::seconds drainTimeout) {
    stop();
}

boost::asio::io_context& IoContextPool::getNext() {
    std::size_t idx = m_nextIndex.fetch_add(1) % m_contexts.size();
    return *m_contexts[idx]->io;
}

boost::asio::io_context& IoContextPool::getMain() {
    return *m_contexts[0]->io;
}

} // namespace tkn
