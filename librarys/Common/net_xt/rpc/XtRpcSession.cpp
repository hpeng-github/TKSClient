#include "stdafx.h"
/**
 *  XtRpcSession.cpp
 *
 *  @since  2026-11-16
 */
#include "stdafx_3rd.h"
#include "declspec_3rd.hpp"
#include "XtRpcSession.h"
#include "XtProtocolHandler.h"
#include "XtRpcDispatcher.h"
#include "XtRpcFuture.h"
#include "XtNetCommand.h"

#include <boost/asio.hpp>
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/detached.hpp>
#include <jsoncons_ext/bson/bson.hpp>

#include "NetFactory.h"
#include "IoContextPool.h"

namespace tkn::xt {

XtRpcSession::XtRpcSession()
    : m_tcpSession(nullptr)
{
}

XtRpcSession::XtRpcSession(TcpSession::Ptr tcpSession)
    : m_tcpSession(std::move(tcpSession))
{
    if (m_tcpSession) {
        // Set decoded message handler
        XtRpcSession* self = this;
        m_tcpSession->setDecodedHandler(
            [self](DecodedMessage msg) {
                self->handleDecodedMessage(std::move(msg));
            });

        m_tcpSession->setCloseHandler(
            [self](TcpSession::Ptr) {
                if (self->m_onDisconnected)
                    self->m_onDisconnected({});
            });
    }
}

// ── Connection management ───────────────────────────────

bool XtRpcSession::connect(std::string_view host, std::uint16_t port)
{
    if (m_tcpSession && m_tcpSession->isConnected())
        return true;

    // Save host/port for auto-reconnect
    m_host = std::string(host);
    m_port = port;
    m_bAutoReconnect = true;

    // 1. Ensure NetFactory is initialized
    tkn::NetFactory::instance().init(8);

    // 2. Get io_context and thread pool
    tkn::IoContextPool& pool = tkn::NetFactory::instance().ioPool();
    boost::asio::io_context& ioc = pool.getNext();

    // 3. Connect via coroutine
    std::future<TcpSession::Ptr> connFuture = boost::asio::co_spawn(
        ioc,
        TcpSession::connect(ioc, pool, host, port),
        boost::asio::use_future);

    try
    {
        m_tcpSession = connFuture.get();
    }
    catch (const std::exception&)
    {
        return false;
    }

    if (!m_tcpSession)
        return false;

    // 4. Inject Xt protocol handler (big-endian 12-byte header)
    std::unique_ptr<XtProtocolHandler> ptrHandler = std::make_unique<XtProtocolHandler>();
    m_tcpSession->setProtocolHandler(std::move(ptrHandler));

    // 5. Wire up decoded/close handlers
    XtRpcSession* self = this;
    m_tcpSession->setDecodedHandler(
        [self](DecodedMessage msg) {
            self->handleDecodedMessage(std::move(msg));
        });

    m_tcpSession->setCloseHandler(
        [self](TcpSession::Ptr) {
            if (self->m_onDisconnected)
                self->m_onDisconnected({});
            // Trigger auto-reconnect if enabled (not an explicit disconnect)
            if (self->m_bAutoReconnect)
                self->startAutoReconnect();
        });

    // 6. Fire connected handler
    if (m_onConnected)
        m_onConnected();

    // 7. Start heartbeat timer
    startHeartbeat();

    return true;
}

void XtRpcSession::disconnect()
{
    // Disable auto-reconnect on explicit disconnect
    m_bAutoReconnect = false;
    stopAutoReconnect();
    stopHeartbeat();

    // Cancel all pending requests
    {
        std::lock_guard<std::mutex> lk(m_pendingMutex);
        for (std::pair<const std::uint32_t, std::shared_ptr<XtRpcFuture>>& kv : m_pending) {
            std::shared_ptr<XtRpcFuture>& future = kv.second;
            future->setError(make_error_code(NetErrc::SessionClosed));
        }
        m_pending.clear();
    }

    if (m_tcpSession)
    {
        m_tcpSession->close();
        m_tcpSession.reset();
    }

    if (m_onDisconnected)
        m_onDisconnected({});
}

XtRpcSession::~XtRpcSession()
{
    stopHeartbeat();
    disconnect();
}

void XtRpcSession::startHeartbeat()
{
    m_heartbeatRunning = true;
    m_heartbeatThread = std::thread([this]() {
        while (m_heartbeatRunning.load())
        {
            // Sleep 10 seconds between heartbeats (server timeout is 45s)
            for (int i = 0; i < 100 && m_heartbeatRunning.load(); ++i)
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            if (!m_heartbeatRunning.load())
                break;
            // Send BSON "ping" notification to keep connection alive
            if (m_tcpSession && m_tcpSession->isConnected())
            {
                jsoncons::json emptyParams;
                bsonNotify("ping", emptyParams);
            }
        }
    });
}

void XtRpcSession::stopHeartbeat()
{
    m_heartbeatRunning = false;
    if (m_heartbeatThread.joinable())
        m_heartbeatThread.join();
}

void XtRpcSession::startAutoReconnect()
{
    // Prevent duplicate reconnect threads
    if (m_reconnectRunning.exchange(true))
        return;

    // 上一个重连线程可能已结束(return)但未被 join, 仍 joinable
    // 直接赋值 std::thread 会 std::terminate, 必须先 join
    if (m_reconnectThread.joinable())
        m_reconnectThread.join();

    m_reconnectThread = std::thread([this]() {
        while (m_bAutoReconnect && m_reconnectRunning.load())
        {
            auto delay = m_reconnectPolicy.nextDelay();
            if (delay.count() < 0)
            {
                // Circuit breaker open — try half-open probe
                if (!m_reconnectPolicy.tryHalfOpen())
                    break;
                delay = m_reconnectPolicy.nextDelay();
            }

            // Sleep with cancellation check (100ms granularity)
            std::int64_t totalMs = delay.count();
            for (std::int64_t i = 0; i < totalMs / 100 && m_reconnectRunning.load(); ++i)
                std::this_thread::sleep_for(std::chrono::milliseconds(100));

            if (!m_reconnectRunning.load() || !m_bAutoReconnect)
                break;

            // Stop heartbeat from old connection
            stopHeartbeat();

            // Clean up old TcpSession before reconnecting
            if (m_tcpSession)
            {
                m_tcpSession->close();
                m_tcpSession.reset();
            }

            // Attempt reconnect
            if (connect(m_host, m_port))
            {
                m_reconnectPolicy.recordSuccess();
                m_reconnectRunning = false;
                return;  // connect() already fires m_onConnected
            }
            else
            {
                m_reconnectPolicy.recordFailure();
            }
        }
        m_reconnectRunning = false;
    });
}

void XtRpcSession::stopAutoReconnect()
{
    m_reconnectRunning = false;
    if (m_reconnectThread.joinable())
        m_reconnectThread.join();
}

void XtRpcSession::setDispatcher(std::shared_ptr<IRpcDispatcher> dispatcher)
{
    m_dispatcher = std::move(dispatcher);
}

void XtRpcSession::handleDecodedMessage(DecodedMessage msg)
{
    // ── Multi-shard accumulation (bsonRequestAll) ─────────────
    // Check if this is a shard for a pending bsonRequestAll
    if (msg.cmd == kBsonRpcCmd) {
        std::shared_ptr<MultiAccum> accum;
        {
            std::lock_guard<std::mutex> lk(m_multiMutex);
            std::unordered_map<std::uint32_t, std::shared_ptr<MultiAccum>>::iterator it =
                m_multiAccum.find(msg.seq);
            if (it != m_multiAccum.end())
                accum = it->second;
        }
        if (accum) {
            // Decode BSON
            std::string bsonStr(reinterpret_cast<const char*>(msg.payload.data()),
                                msg.payload.size());
            jsoncons::json resp;
            try {
                resp = jsoncons::bson::decode_bson<jsoncons::json>(bsonStr);
            } catch (...) {
                std::lock_guard<std::mutex> lk(accum->mtx);
                accum->error = true;
                accum->cv.notify_all();
                return;
            }

            // Check status
            if (resp.contains("status") && resp["status"].as<int>() != 0) {
                std::lock_guard<std::mutex> lk(accum->mtx);
                accum->error = true;
                accum->cv.notify_all();
                return;
            }

            // Extract params
            jsoncons::json shardParams;
            if (resp.contains("params"))
                shardParams = resp["params"];

            // Check marker: 1 = end, 0 = continue, absent = single
            bool bEnd = true;
            if (resp.contains("marker"))
                bEnd = (resp["marker"].as<int>() & 1) == 1;
            // Fallback: params.last (some servers put last in params)
            if (bEnd && resp.contains("params") && resp["params"].contains("last")) {
                bEnd = resp["params"]["last"].as<bool>();
            }

            {
                std::lock_guard<std::mutex> lk(accum->mtx);
                accum->shards.push_back(std::move(shardParams));
                if (bEnd) {
                    accum->done = true;
                    accum->cv.notify_all();
                }
            }
            return;
        }
    }

    // Check if this is a response to a pending request
    {
        std::lock_guard<std::mutex> lk(m_pendingMutex);
        std::unordered_map<std::uint32_t, std::shared_ptr<XtRpcFuture>>::iterator it = m_pending.find(msg.seq);
        if (it != m_pending.end()) {
            // Response to our request
            std::shared_ptr<XtRpcFuture> future = it->second;

            // Check if it's a multi-response end marker
            if (msg.cmd == static_cast<std::uint16_t>(XtCmd::MultiRespEnd)) {
                future->endMultiResponse();
                m_pending.erase(it);
            } else if (future->isMultiResponse()) {
                future->addMultiResponse(std::move(msg.payload));
                // Keep pending for potential more responses
            } else {
                future->setValue(std::move(msg.payload));
                m_pending.erase(it);
            }
            return;
        }
    }

    // Check if this is a subscribed push
    {
        std::lock_guard<std::mutex> lk(m_subMutex);
        std::unordered_map<std::uint16_t, XtSubCallbackFunc>::iterator it = m_subCallbacks.find(msg.cmd);
        if (it != m_subCallbacks.end()) {
            it->second(msg.payload);
            return;
        }
    }

    // Otherwise, dispatch to handler (server-side request)
    if (m_dispatcher) {
        m_dispatcher->dispatch(msg, m_tcpSession);
    }
}

RpcFuturePtr XtRpcSession::request(std::uint16_t cmd, ByteSpan payload,
                                   std::chrono::milliseconds timeout)
{
    if (!m_tcpSession || !m_tcpSession->isConnected())
        return nullptr;

    std::uint32_t seq = m_nextSeq.fetch_add(1);

    // Get protocol handler for encoding (works with any IProtocolHandler)
    IProtocolHandler* protoHandler = m_tcpSession ? m_tcpSession->protocolHandler() : nullptr;

    // Create future with the session's io_context (for timeout timer)
    std::shared_ptr<XtRpcFuture> future = std::make_shared<XtRpcFuture>(
        m_tcpSession->ioContext(), timeout);

    // Register pending request
    {
        std::lock_guard<std::mutex> lk(m_pendingMutex);
        m_pending[seq] = future;
    }

    // Encode and send
    OutboundMessage msg;
    msg.cmd = cmd;
    msg.seq = seq;
    msg.payload = payload;

    if (protoHandler) {
        ByteVec encoded = protoHandler->encode(msg);
        m_tcpSession->sendAsync(ByteSpan(encoded.data(), encoded.size()));
    }

    return future;
}

void XtRpcSession::notify(std::uint16_t cmd, ByteSpan payload)
{
    if (!m_tcpSession || !m_tcpSession->isConnected())
        return;

    std::uint32_t seq = m_nextSeq.fetch_add(1);

    OutboundMessage msg;
    msg.cmd = cmd;
    msg.seq = seq;
    msg.payload = payload;

    IProtocolHandler* protoHandler = m_tcpSession->protocolHandler();
    if (protoHandler) {
        ByteVec encoded = protoHandler->encode(msg);
        m_tcpSession->sendAsync(ByteSpan(encoded.data(), encoded.size()));
    }
}

void XtRpcSession::push(std::uint16_t cmd, ByteSpan payload)
{
    // Push is same as notify from server perspective
    notify(cmd, payload);
}

RpcFuturePtr XtRpcSession::subscribe(std::uint16_t cmd, ByteSpan payload)
{
    // Subscribe is like request but expects multiple responses
    RpcFuturePtr future = request(cmd, payload);
    if (future) {
        future->setMultiResponse(true);

        // Register callback map
        std::lock_guard<std::mutex> lk(m_subMutex);
        // The responses will come with the same seq
        // We'll handle them in handleDecodedMessage
    }
    return future;
}

void XtRpcSession::setConnectedHandler(ConnectedHandler h)
{
    m_onConnected = std::move(h);
    if (m_onConnected && m_tcpSession && m_tcpSession->isConnected())
        m_onConnected();
}

void XtRpcSession::setDisconnectedHandler(DisconnectedHandler h)
{
    m_onDisconnected = std::move(h);
}

void XtRpcSession::setErrorHandler(ErrorHandler h)
{
    m_onError = std::move(h);
    if (m_tcpSession) {
        m_tcpSession->setErrorHandler(
            [self = this](TcpSession::Ptr, std::error_code ec) {
                if (self->m_onError)
                    self->m_onError(ec);
            });
    }
}

XtProtocolHandler* XtRpcSession::xtProtocolHandler() const
{
    if (!m_tcpSession)
        return nullptr;
    IProtocolHandler* ph = m_tcpSession->protocolHandler();
    return dynamic_cast<XtProtocolHandler*>(ph);
}

// ── BSON convenience layer ───────────────────────────────

jsoncons::json XtRpcSession::bsonRequest(const std::string& strFunc,
                                          const jsoncons::json& params,
                                          std::chrono::milliseconds timeout)
{
    // Build BSON envelope: {func, params}
    jsoncons::json req;
    req["func"]   = strFunc;
    req["params"] = params;

    // Encode to BSON
    std::string bsonBuf;
    jsoncons::bson::encode_bson(req, bsonBuf);

    // Send RPC request
    RpcFuturePtr future = request(kBsonRpcCmd,
        ByteSpan(reinterpret_cast<const Byte*>(bsonBuf.data()), bsonBuf.size()),
        timeout);
    if (!future)
        return jsoncons::json::object();

    // Wait for response
    Result<ByteVec> result = future->get(timeout);
    if (!result)
        return jsoncons::json::object();

    // Decode BSON response
    const ByteVec& payload = result.value();
    std::string bsonStr(reinterpret_cast<const char*>(payload.data()),
                        payload.size());
    jsoncons::json resp;
    try {
        resp = jsoncons::bson::decode_bson<jsoncons::json>(bsonStr);
    } catch (...) {
        return jsoncons::json::object();
    }

    // Check status field
    if (resp.contains("status") && resp["status"].as<int>() != 0)
        return jsoncons::json::object();

    // Return params
    if (resp.contains("params"))
        return resp["params"];
    return jsoncons::json::object();
}

RpcFuturePtr XtRpcSession::bsonSubscribe(const std::string& strFunc,
                                           const jsoncons::json& params,
                                           std::function<void(const jsoncons::json&)> callback)
{
    // Build BSON envelope
    jsoncons::json req;
    req["func"]   = strFunc;
    req["params"] = params;

    // Encode to BSON
    std::string bsonBuf;
    jsoncons::bson::encode_bson(req, bsonBuf);

    // Subscribe (multi-response)
    RpcFuturePtr future = subscribe(kBsonRpcCmd,
        ByteSpan(reinterpret_cast<const Byte*>(bsonBuf.data()), bsonBuf.size()));

    if (future) {
        // Set multi-response callback that decodes BSON to JSON
        std::shared_ptr<XtRpcFuture> xtFuture =
            std::dynamic_pointer_cast<XtRpcFuture>(future);
        if (xtFuture) {
            xtFuture->setMultiCallback(
                [callback](const ByteVec& data) {
                    std::string bsonStr(
                        reinterpret_cast<const char*>(data.data()),
                        data.size());
                    try {
                        jsoncons::json resp =
                            jsoncons::bson::decode_bson<jsoncons::json>(bsonStr);
                        callback(resp);
                    } catch (...) {
                        // BSON decode failed, skip
                    }
                });
        }
    }

    return future;
}

void XtRpcSession::bsonNotify(const std::string& strFunc,
                               const jsoncons::json& params)
{
    // Build BSON envelope
    jsoncons::json req;
    req["func"]   = strFunc;
    req["params"] = params;

    // Encode to BSON
    std::string bsonBuf;
    jsoncons::bson::encode_bson(req, bsonBuf);

    // Send notification
    notify(kBsonRpcCmd,
        ByteSpan(reinterpret_cast<const Byte*>(bsonBuf.data()), bsonBuf.size()));
}

std::vector<jsoncons::json> XtRpcSession::bsonRequestAll(const std::string& strFunc,
                                                          const jsoncons::json& params,
                                                          std::chrono::milliseconds timeout)
{
    std::vector<jsoncons::json> result;

    if (!m_tcpSession || !m_tcpSession->isConnected())
        return result;

    // Build BSON envelope
    jsoncons::json req;
    req["func"]   = strFunc;
    req["params"] = params;

    std::string bsonBuf;
    jsoncons::bson::encode_bson(req, bsonBuf);

    // Get seq that will be used (request() generates it internally, so we
    // pre-generate here to register the accumulator before sending)
    std::uint32_t seq = m_nextSeq.fetch_add(1);

    // Register accumulator
    std::shared_ptr<MultiAccum> accum = std::make_shared<MultiAccum>();
    {
        std::lock_guard<std::mutex> lk(m_multiMutex);
        m_multiAccum[seq] = accum;
    }

    // Encode and send with the pre-generated seq
    IProtocolHandler* protoHandler = m_tcpSession->protocolHandler();
    if (!protoHandler)
    {
        std::lock_guard<std::mutex> lk(m_multiMutex);
        m_multiAccum.erase(seq);
        return result;
    }

    OutboundMessage msg;
    msg.cmd = kBsonRpcCmd;
    msg.seq = seq;
    msg.payload = ByteSpan(reinterpret_cast<const Byte*>(bsonBuf.data()), bsonBuf.size());

    ByteVec encoded = protoHandler->encode(msg);
    m_tcpSession->sendAsync(ByteSpan(encoded.data(), encoded.size()));

    // Wait for all shards (marker=1) or timeout
    {
        std::unique_lock<std::mutex> lk(accum->mtx);
        bool bDone = accum->cv.wait_for(lk, timeout, [&accum]() {
            return accum->done || accum->error;
        });
        if (!bDone)
        {
            // Timeout — mark error so late shards are dropped
            accum->error = true;
        }
        result = accum->shards;
    }

    // Clean up accumulator
    {
        std::lock_guard<std::mutex> lk(m_multiMutex);
        m_multiAccum.erase(seq);
    }

    return result;
}

} // namespace tkn::xt
