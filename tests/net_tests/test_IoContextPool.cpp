/**
 *  test_IoContextPool.cpp — unit tests for IoContextPool
 */
#include <gtest/gtest.h>
#include "IoContextPool.h"

#include <boost/asio.hpp>
#include <atomic>

using namespace tkn;

TEST(IoContextPool, CreateWithSize) {
    IoContextPool pool(4);
    EXPECT_EQ(pool.size(), 4u);
    EXPECT_FALSE(pool.isRunning());
}

TEST(IoContextPool, StartAndStop) {
    IoContextPool pool(2);
    pool.start();
    EXPECT_TRUE(pool.isRunning());

    pool.stop();
    EXPECT_FALSE(pool.isRunning());
}

TEST(IoContextPool, GetNextRoundRobin) {
    IoContextPool pool(3);
    pool.start();

    boost::asio::io_context& ioc1 = pool.getNext();
    boost::asio::io_context& ioc2 = pool.getNext();
    boost::asio::io_context& ioc3 = pool.getNext();
    boost::asio::io_context& ioc4 = pool.getNext();

    // Round-robin: 4th should wrap around to 1st
    EXPECT_EQ(&ioc1, &ioc4);
    EXPECT_NE(&ioc1, &ioc2);
    EXPECT_NE(&ioc2, &ioc3);

    pool.stop();
}

TEST(IoContextPool, GetMain) {
    IoContextPool pool(3);
    boost::asio::io_context& main = pool.getMain();
    boost::asio::io_context& first = pool.getNext();

    // Main should be the first io_context
    EXPECT_EQ(&main, &first);
}

TEST(IoContextPool, PostWork) {
    IoContextPool pool(2);
    pool.start();

    std::atomic<r_int32> counter{0};
    boost::asio::io_context& ioc = pool.getNext();

    boost::asio::post(ioc, [&counter]() {
        counter.fetch_add(1);
    });

    // Wait for work to complete
    ioc.poll();
    EXPECT_EQ(counter.load(), 1);

    pool.stop();
}

TEST(IoContextPool, DefaultSizeUsesHardwareConcurrency) {
    IoContextPool pool(0); // 0 = hardware_concurrency
    EXPECT_GT(pool.size(), 0u);
}
