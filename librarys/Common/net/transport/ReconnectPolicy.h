/**
 *  ReconnectPolicy.h — circuit-breaker reconnect with exponential backoff + jitter
 *
 *  States: Closed (normal) → Open (stop reconnecting) → HalfOpen (probe)
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_RECONNECTPOLICY_H__
#define __TKN_NET_RECONNECTPOLICY_H__

#include "core/NetDefs.h"

#include <chrono>
#include <random>
#include <atomic>
#include <mutex>

namespace tkn {

class ReconnectPolicy {
public:
    enum class State { Closed, Open, HalfOpen };

    ReconnectPolicy(std::chrono::milliseconds initialDelay = std::chrono::seconds(1),
                    std::chrono::milliseconds maxDelay     = std::chrono::seconds(30),
                    std::size_t failureThreshold            = 10)
        : m_initialDelay(initialDelay)
        , m_maxDelay(maxDelay)
        , m_failureThreshold(failureThreshold)
        , m_rng(std::random_device{}())
    {}

    /// Next reconnect delay (exponential backoff + random jitter)
    std::chrono::milliseconds nextDelay() {
        if (m_state.load() == static_cast<r_int32>(State::Open))
            return std::chrono::milliseconds(-1);  // circuit open: don't reconnect

        // Exponential backoff: initial * 2^failures, capped at max
        std::size_t exp = m_consecutiveFailures.load();
        if (exp > 20) exp = 20;  // prevent overflow

        r_int64 base = m_initialDelay.count() * (1LL << exp);
        if (base > m_maxDelay.count())
            base = m_maxDelay.count();

        // Add random jitter [0, base/4)
        std::uniform_int_distribution<r_int64> dist(0, base / 4);
        r_int64 jitter = dist(m_rng);

        return std::chrono::milliseconds(base + jitter);
    }

    State state() const {
        return static_cast<State>(m_state.load());
    }

    void recordSuccess() {
        m_consecutiveFailures.store(0);
        m_state.store(static_cast<r_int32>(State::Closed));
    }

    void recordFailure() {
        std::size_t n = m_consecutiveFailures.fetch_add(1) + 1;
        if (n >= m_failureThreshold) {
            m_state.store(static_cast<r_int32>(State::Open));
            std::lock_guard<std::mutex> lk(m_failureMutex);
            m_lastFailure = std::chrono::steady_clock::now();
        } else if (m_state.load() == static_cast<r_int32>(State::HalfOpen)) {
            // Half-open probe failed, go back to Open
            m_state.store(static_cast<r_int32>(State::Open));
            std::lock_guard<std::mutex> lk(m_failureMutex);
            m_lastFailure = std::chrono::steady_clock::now();
        }
    }

    /// Check if circuit should transition from Open → HalfOpen (probe)
    /// @param openDuration Duration to stay in Open before probing
    bool tryHalfOpen(std::chrono::seconds openDuration = std::chrono::seconds(60)) {
        if (static_cast<State>(m_state.load()) != State::Open)
            return false;

        std::chrono::steady_clock::time_point lastFailure;
        {
            std::lock_guard<std::mutex> lk(m_failureMutex);
            lastFailure = m_lastFailure;
        }
        std::chrono::steady_clock::duration elapsed = std::chrono::steady_clock::now() - lastFailure;
        if (elapsed >= openDuration) {
            m_state.store(static_cast<r_int32>(State::HalfOpen));
            return true;
        }
        return false;
    }

    std::size_t consecutiveFailures() const {
        return m_consecutiveFailures.load();
    }

private:
    std::chrono::milliseconds              m_initialDelay;
    std::chrono::milliseconds              m_maxDelay;
    std::size_t                            m_failureThreshold;
    std::atomic<std::size_t>               m_consecutiveFailures{0};
    std::atomic<r_int32>                   m_state{static_cast<r_int32>(State::Closed)};
    std::chrono::steady_clock::time_point  m_lastFailure;
    std::mt19937                            m_rng;
    std::mutex                              m_failureMutex;
};

} // namespace tkn

#endif // __TKN_NET_RECONNECTPOLICY_H__
