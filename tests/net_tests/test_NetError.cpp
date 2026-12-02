/**
 *  test_NetError.cpp — unit tests for NetError
 */
#include <gtest/gtest.h>
#include "NetError.h"

using namespace tkn;

TEST(NetError, MakeErrorCode) {
    std::error_code ec = make_error_code(NetErrc::NotConnected);
    EXPECT_TRUE(ec);
    EXPECT_EQ(ec.value(), static_cast<r_int32>(NetErrc::NotConnected));
}

TEST(NetError, CategoryName) {
    std::error_code ec = make_error_code(NetErrc::ConnectionTimeout);
    EXPECT_STREQ(ec.category().name(), "tkn::net");
}

TEST(NetError, MessageContent) {
    std::error_code ec = make_error_code(NetErrc::ConnectionRefused);
    EXPECT_FALSE(ec.message().empty());
    EXPECT_NE(ec.message().find("refused"), std::string::npos);
}

TEST(NetError, OkIsFalse) {
    std::error_code ec = make_error_code(NetErrc::Ok);
    EXPECT_FALSE(ec);
}

TEST(NetError, IsErrorCodeEnum) {
    // Verify that NetErrc is registered as error_code enum
    // This allows implicit conversion in functions returning std::error_code
    std::error_code ec = NetErrc::SendBufferFull;
    EXPECT_TRUE(ec);
    EXPECT_EQ(ec.value(), static_cast<r_int32>(NetErrc::SendBufferFull));
}

TEST(NetError, DifferentErrorsAreDifferent) {
    std::error_code e1 = make_error_code(NetErrc::ConnectionReset);
    std::error_code e2 = make_error_code(NetErrc::ConnectionTimeout);
    EXPECT_NE(e1, e2);
}
