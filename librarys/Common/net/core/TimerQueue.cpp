/**
 *  TimerQueue.cpp
 *
 *  @since  2026-11-16
 */
#include "stdafx.h"
#include "declspec_3rd.hpp"
#include "core/TimerQueue.h"

namespace tkn {

TimerQueue::TimerId TimerQueue::addTimer(std::chrono::milliseconds delay, Callback cb) {
    TimerId id = m_nextId.fetch_add(1);
    std::chrono::steady_clock::time_point expiry = std::chrono::steady_clock::now() + delay;

    bool needReschedule = false;
    {
        std::lock_guard<std::mutex> lk(m_mutex);
        if (m_entries.empty() || expiry < m_entries.begin()->first)
            needReschedule = true;
        m_entries[expiry].push_back({id, std::move(cb)});
    }

    if (needReschedule)
        scheduleNext();
    return id;
}

bool TimerQueue::cancel(TimerId id) {
    std::lock_guard<std::mutex> lk(m_mutex);
    for (std::map<std::chrono::steady_clock::time_point, std::vector<Entry>>::iterator it = m_entries.begin(); it != m_entries.end(); ++it) {
        std::vector<Entry>& vec = it->second;
        for (std::vector<Entry>::iterator vit = vec.begin(); vit != vec.end(); ++vit) {
            if (vit->id == id) {
                vec.erase(vit);
                if (vec.empty())
                    m_entries.erase(it);
                return true;
            }
        }
    }
    return false;
}

void TimerQueue::cancelAll() {
    {
        std::lock_guard<std::mutex> lk(m_mutex);
        m_entries.clear();
    }
    boost::system::error_code ec;
    m_timer.cancel(ec);
}

void TimerQueue::scheduleNext() {
    std::chrono::steady_clock::time_point nextExpiry;
    {
        std::lock_guard<std::mutex> lk(m_mutex);
        if (m_entries.empty())
            return;
        nextExpiry = m_entries.begin()->first;
    }

    m_timer.expires_at(nextExpiry);
    m_timer.async_wait([this](const boost::system::error_code& ec) {
        if (ec) // cancelled
            return;

        std::vector<Entry> toFire;
        {
            std::lock_guard<std::mutex> lk(m_mutex);
            std::map<std::chrono::steady_clock::time_point, std::vector<Entry>>::iterator it = m_entries.begin();
            if (it != m_entries.end()) {
                toFire = std::move(it->second);
                m_entries.erase(it);
            }
        }

        for (Entry& e : toFire) {
            if (e.callback)
                e.callback();
        }

        scheduleNext();
    });
}

} // namespace tkn
