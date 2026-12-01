/**
 *  TimerQueue.h — unified timer management using a single steady_timer
 *
 *  Replaces per-connection deadline_timer with a shared min-heap timer queue.
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_TIMERQUEUE_H__
#define __TKN_NET_TIMERQUEUE_H__

#include "core/NetDefs.h"

#include <boost/asio.hpp>
#include <boost/asio/steady_timer.hpp>

#include <map>
#include <atomic>
#include <mutex>

namespace tkn {

class DLL_TRANS_NET TimerQueue {
public:
    using Callback = std::function<void()>;
    using TimerId  = std::uint64_t;

    explicit TimerQueue(boost::asio::io_context& ioc)
        : m_timer(ioc) {}

    /// Schedule a one-shot timer; returns a TimerId for cancellation
    TimerId addTimer(std::chrono::milliseconds delay, Callback cb);

    /// Cancel a timer by id; returns true if cancelled
    bool cancel(TimerId id);

    /// Cancel all timers
    void cancelAll();

private:
    struct Entry {
        TimerId    id;
        Callback   callback;
    };

    void scheduleNext();

    boost::asio::steady_timer m_timer;
    std::map<std::chrono::steady_clock::time_point, std::vector<Entry>> m_entries;
    std::mutex m_mutex;
    std::atomic<TimerId> m_nextId{1};
};

} // namespace tkn

#endif // __TKN_NET_TIMERQUEUE_H__
