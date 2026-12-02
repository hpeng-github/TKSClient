/**
 *  test_TimerQueue.cpp — unit tests for TimerQueue
 */
#include <gtest/gtest.h>
#include "TimerQueue.h"

#include <boost/asio.hpp>
#include <atomic>

using namespace tkn;

TEST(TimerQueue, AddAndFire) {
    boost::asio::io_context ioc;
    TimerQueue tq(ioc);

    std::atomic<bool> fired{false};
    TimerQueue::TimerID id = tq.addTimer(std::chrono::milliseconds(50), [&fired]() {
        fired.store(true);
    });

    EXPECT_NE(id, 0u);

    // Run io_context to process timer
    ioc.run_for(std::chrono::milliseconds(200));
    EXPECT_TRUE(fired.load());
}

TEST(TimerQueue, Cancel) {
    boost::asio::io_context ioc;
    TimerQueue tq(ioc);

    std::atomic<bool> fired{false};
    TimerQueue::TimerID id = tq.addTimer(std::chrono::milliseconds(500), [&fired]() {
        fired.store(true);
    });

    bool cancelled = tq.cancel(id);
    EXPECT_TRUE(cancelled);

    ioc.run_for(std::chrono::milliseconds(100));
    EXPECT_FALSE(fired.load());
}

TEST(TimerQueue, MultipleTimers) {
    boost::asio::io_context ioc;
    TimerQueue tq(ioc);

    std::atomic<r_int32> count{0};
    tq.addTimer(std::chrono::milliseconds(10), [&count]() { count.fetch_add(1); });
    tq.addTimer(std::chrono::milliseconds(20), [&count]() { count.fetch_add(1); });
    tq.addTimer(std::chrono::milliseconds(30), [&count]() { count.fetch_add(1); });

    ioc.run_for(std::chrono::milliseconds(100));
    EXPECT_EQ(count.load(), 3);
}

TEST(TimerQueue, CancelAll) {
    boost::asio::io_context ioc;
    TimerQueue tq(ioc);

    std::atomic<r_int32> count{0};
    tq.addTimer(std::chrono::milliseconds(500), [&count]() { count.fetch_add(1); });
    tq.addTimer(std::chrono::milliseconds(500), [&count]() { count.fetch_add(1); });

    tq.cancelAll();

    ioc.run_for(std::chrono::milliseconds(100));
    EXPECT_EQ(count.load(), 0);
}
