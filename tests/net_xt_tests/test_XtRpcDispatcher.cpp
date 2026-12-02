/**
 *  test_XtRpcDispatcher.cpp — unit tests for XtRpcDispatcher
 */
#include <gtest/gtest.h>
#include "XtRpcDispatcher.h"
#include "XtNetCommand.h"

#include <atomic>

using namespace tkn::xt;

TEST(XtRpcDispatcher, RegisterAndDispatch) {
    XtRpcDispatcher dispatcher;

    std::atomic<bool> called{false};
    dispatcher.registerHandler(static_cast<std::uint16_t>(XtCmd::Rpc),
        [&called](const DecodedMessage& msg, TcpSessionPtr session) {
            called.store(true);
            EXPECT_EQ(msg.cmd, static_cast<std::uint16_t>(XtCmd::Rpc));
        });

    DecodedMessage msg;
    msg.cmd = static_cast<std::uint16_t>(XtCmd::Rpc);
    msg.seq = 1;

    dispatcher.dispatch(msg, nullptr);
    EXPECT_TRUE(called.load());
}

TEST(XtRpcDispatcher, UnregisterHandler) {
    XtRpcDispatcher dispatcher;

    std::atomic<r_int32> count{0};
    dispatcher.registerHandler(static_cast<std::uint16_t>(XtCmd::Heartbeat),
        [&count](const DecodedMessage&, TcpSessionPtr) {
            count.fetch_add(1);
        });

    DecodedMessage msg;
    msg.cmd = static_cast<std::uint16_t>(XtCmd::Heartbeat);

    dispatcher.dispatch(msg, nullptr);
    EXPECT_EQ(count.load(), 1);

    dispatcher.unregisterHandler(static_cast<std::uint16_t>(XtCmd::Heartbeat));

    dispatcher.dispatch(msg, nullptr);
    EXPECT_EQ(count.load(), 1); // Should not increment again
}

TEST(XtRpcDispatcher, NoHandlerSilentDrop) {
    XtRpcDispatcher dispatcher;

    DecodedMessage msg;
    msg.cmd = 0xFFFF; // Unregistered command

    // Should not crash — just silently drops
    EXPECT_NO_THROW(dispatcher.dispatch(msg, nullptr));
}

TEST(XtRpcDispatcher, HandlerCount) {
    XtRpcDispatcher dispatcher;

    EXPECT_EQ(dispatcher.handlerCount(), 0u);

    dispatcher.registerHandler(0x0001, [](const DecodedMessage&, TcpSessionPtr) {});
    EXPECT_EQ(dispatcher.handlerCount(), 1u);

    dispatcher.registerHandler(0x0002, [](const DecodedMessage&, TcpSessionPtr) {});
    EXPECT_EQ(dispatcher.handlerCount(), 2u);

    dispatcher.unregisterHandler(0x0001);
    EXPECT_EQ(dispatcher.handlerCount(), 1u);
}

TEST(XtRpcDispatcher, RegisterWithXtCmdEnum) {
    XtRpcDispatcher dispatcher;

    std::atomic<std::uint16_t> receivedCmd{0};
    dispatcher.registerHandler(XtCmd::Subscribe,
        [&receivedCmd](const DecodedMessage& msg, TcpSessionPtr) {
            receivedCmd.store(msg.cmd);
        });

    DecodedMessage msg;
    msg.cmd = static_cast<std::uint16_t>(XtCmd::Subscribe);

    dispatcher.dispatch(msg, nullptr);
    EXPECT_EQ(receivedCmd.load(), static_cast<std::uint16_t>(XtCmd::Subscribe));
}

TEST(XtRpcDispatcher, MultipleHandlersDifferentCmds) {
    XtRpcDispatcher dispatcher;

    std::atomic<r_int32> rpcCount{0};
    std::atomic<r_int32> pushCount{0};

    dispatcher.registerHandler(static_cast<std::uint16_t>(XtCmd::Rpc),
        [&rpcCount](const DecodedMessage&, TcpSessionPtr) { rpcCount.fetch_add(1); });
    dispatcher.registerHandler(static_cast<std::uint16_t>(XtCmd::Push),
        [&pushCount](const DecodedMessage&, TcpSessionPtr) { pushCount.fetch_add(1); });

    DecodedMessage rpcMsg;
    rpcMsg.cmd = static_cast<std::uint16_t>(XtCmd::Rpc);
    dispatcher.dispatch(rpcMsg, nullptr);

    DecodedMessage pushMsg;
    pushMsg.cmd = static_cast<std::uint16_t>(XtCmd::Push);
    dispatcher.dispatch(pushMsg, nullptr);

    EXPECT_EQ(rpcCount.load(), 1);
    EXPECT_EQ(pushCount.load(), 1);
}
