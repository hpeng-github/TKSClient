/**
 *  test_ReconnectPolicy.cpp — unit tests for ReconnectPolicy
 */
#include <gtest/gtest.h>
#include "ReconnectPolicy.h"

using namespace tkn;

TEST(ReconnectPolicy, InitialState) {
    ReconnectPolicy policy(std::chrono::seconds(1), std::chrono::seconds(30), 10);
    EXPECT_EQ(policy.state(), ReconnectPolicy::State::Closed);
    EXPECT_EQ(policy.consecutiveFailures(), 0u);
}

TEST(ReconnectPolicy, FirstDelayIsInitial) {
    ReconnectPolicy policy(std::chrono::seconds(1), std::chrono::seconds(30), 10);
    std::chrono::milliseconds delay = policy.nextDelay();

    // Base = 1s * 2^0 = 1s, jitter = [0, 250ms)
    EXPECT_GE(delay.count(), 1000);
    EXPECT_LT(delay.count(), 1250);
}

TEST(ReconnectPolicy, ExponentialBackoff) {
    ReconnectPolicy policy(std::chrono::seconds(1), std::chrono::seconds(30), 10);

    policy.recordFailure(); // 1 failure
    std::chrono::milliseconds d1 = policy.nextDelay();

    policy.recordFailure(); // 2 failures
    std::chrono::milliseconds d2 = policy.nextDelay();

    // d2 should be roughly 2x d1 (exponential backoff)
    EXPECT_GT(d2.count(), d1.count());
}

TEST(ReconnectPolicy, MaxDelayCap) {
    ReconnectPolicy policy(std::chrono::seconds(1), std::chrono::seconds(5), 100);

    // Simulate many failures
    for (std::size_t i = 0; i < 20; ++i)
        policy.recordFailure();

    std::chrono::milliseconds delay = policy.nextDelay();

    // Should be capped at max (5s) + jitter (25% = 1.25s)
    EXPECT_LE(delay.count(), 6250);
}

TEST(ReconnectPolicy, CircuitOpensAfterThreshold) {
    ReconnectPolicy policy(std::chrono::seconds(1), std::chrono::seconds(30), 5);

    for (std::size_t i = 0; i < 5; ++i)
        policy.recordFailure();

    EXPECT_EQ(policy.state(), ReconnectPolicy::State::Open);

    // When open, nextDelay returns -1 (don't reconnect)
    std::chrono::milliseconds delay = policy.nextDelay();
    EXPECT_EQ(delay.count(), -1);
}

TEST(ReconnectPolicy, SuccessResetsToClosed) {
    ReconnectPolicy policy(std::chrono::seconds(1), std::chrono::seconds(30), 5);

    policy.recordFailure();
    policy.recordFailure();
    EXPECT_EQ(policy.consecutiveFailures(), 2u);

    policy.recordSuccess();
    EXPECT_EQ(policy.state(), ReconnectPolicy::State::Closed);
    EXPECT_EQ(policy.consecutiveFailures(), 0u);
}

TEST(ReconnectPolicy, TryHalfOpen) {
    ReconnectPolicy policy(std::chrono::seconds(1), std::chrono::seconds(30), 3);

    for (std::size_t i = 0; i < 3; ++i)
        policy.recordFailure();

    EXPECT_EQ(policy.state(), ReconnectPolicy::State::Open);

    // Immediately after open, should NOT transition to half-open
    EXPECT_FALSE(policy.tryHalfOpen(std::chrono::seconds(60)));

    // After open duration, should transition
    // (Can't easily test time-based behavior in unit test without mocking clock)
}
