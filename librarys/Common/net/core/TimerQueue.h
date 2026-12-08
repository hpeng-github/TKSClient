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
#include <unordered_map>
#include <atomic>
#include <mutex>

namespace tkn {

class DLL_TRANS_NET TimerQueue {
public:
    using Callback = std::function<void()>;
    using TimerID  = r_uint64;

    explicit TimerQueue(boost::asio::io_context& ioc)
        : m_timer(ioc) {}

    /// Schedule a one-shot timer; returns a TimerID for cancellation
    TimerID addTimer(std::chrono::milliseconds delay, Callback cb);

    /// Cancel a timer by id; returns true if cancelled
    bool cancel(TimerID id);

    /// Cancel all timers
    void cancelAll();

private:
    struct Entry {
        TimerID    id;
        Callback   callback;
    };

    void scheduleNext();

    boost::asio::steady_timer m_timer;
    std::map<std::chrono::steady_clock::time_point, std::vector<Entry> > m_entries;
    std::unordered_map<TimerID, std::chrono::steady_clock::time_point> m_index;
    std::mutex m_mutex;
    std::atomic<TimerID> m_nextID{1};
};

} // namespace tkn

#endif // __TKN_NET_TIMERQUEUE_H__
