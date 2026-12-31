#include "stdafx_3rd.h"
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
#include <utils/Log/CLogCenter.h>

namespace tkn::xt {

XtRpcSession::XtRpcSession()
    : m_tcpSession(nullptr)
{
}

XtRpcSession::XtRpcSession(TcpSession::Ptr tcpSession)
    : m_tcpSession(std::move(tcpSession))
{
    // Callbacks are set up in setupCallbacks() after shared_ptr construction
}

void XtRpcSession::setupCallbacks()
{
    if (!m_tcpSession)
        return;

    XtRpcSession* self = this;

    m_tcpSession->setDecodedHandler(
        [self](DecodedMessage msg) {
            self->handleDecodedMessage(std::move(msg));
        });

    m_tcpSession->setCloseHandler(
        [self](TcpSession::Ptr pClosed) {
            // 忽略旧会话的关闭回调: 重连时旧会话被替换后, 其 close/handleClosed 仍可能再次回调,
            // 若不拦截会再次触发 startAutoReconnect, 把刚建立的新连接关掉 → 无限重连+反复 resubscribe
            if (!self->m_tcpSession || pClosed.get() != self->m_tcpSession.get())
                return;
            if (self->m_onDisconnected)
                self->m_onDisconnected({});
            if (self->m_bAutoReconnect)
                self->startAutoReconnect();
        });

    m_tcpSession->setErrorHandler(
        [self](TcpSession::Ptr pSession, std::error_code ec) {
            // 旧会话的延迟错误回调不应污染新连接的状态
            if (!self->m_tcpSession || pSession.get() != self->m_tcpSession.get())
                return;
            if (self->m_onError)
                self->m_onError(ec);
        });
}

// ── Connection management ───────────────────────────────

bool XtRpcSession::connect(std::string_view host, r_uint16 port)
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

    // 5. Wire up decoded/close handlers (uses weak_ptr for safety)
    setupCallbacks();

    // 重连成功日志: 在 onConnected 之前打, 保证先于重新订阅日志输出
    if (m_reconnectRunning.load())
        LOGI("[RECONN] reconnect success: host={}, port={}", m_host, m_port);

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
        for (std::pair<const r_uint32, std::shared_ptr<XtRpcFuture> >& kv : m_pending) {
            std::shared_ptr<XtRpcFuture>& future = kv.second;
            future->setError(make_error_code(NetErrc::SessionClosed));
        }
        m_pending.clear();
    }

    if (m_tcpSession)
    {
        // Clear callbacks on TcpSession (posted to strand) to prevent
        // use-after-free: pending strand handlers will find null callbacks
        m_tcpSession->clearHandlers();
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
            for (r_int32 i = 0; i < 100 && m_heartbeatRunning.load(); ++i)
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            if (!m_heartbeatRunning.load())
                break;
            // Send BSON "ping" notification to keep connection alive
            if (m_tcpSession && m_tcpSession->isConnected())
            {
                jsoncons::json emptyParams;
                notify("ping", emptyParams);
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
        LOGW("[RECONN] reconnect start: host={}, port={}, failures={}",
             m_host, m_port, m_reconnectPolicy.consecutiveFailures());
        while (m_bAutoReconnect && m_reconnectRunning.load())
        {
            std::chrono::milliseconds delay = m_reconnectPolicy.nextDelay();
            if (delay.count() < 0)
            {
                // Circuit breaker open — try half-open probe
                if (!m_reconnectPolicy.tryHalfOpen())
                {
                    LOGW("[RECONN] circuit breaker open, give up (failures={})",
                         m_reconnectPolicy.consecutiveFailures());
                    break;
                }
                LOGI("[RECONN] half-open probe attempt");
                delay = m_reconnectPolicy.nextDelay();
            }

            LOGI("[RECONN] backoff wait {}ms before attempt (failures={})",
                 delay.count(), m_reconnectPolicy.consecutiveFailures());

            // Sleep with cancellation check (100ms granularity)
            r_int64 totalMs = delay.count();
            for (r_int64 i = 0; i < totalMs / 100 && m_reconnectRunning.load(); ++i)
                std::this_thread::sleep_for(std::chrono::milliseconds(100));

            if (!m_reconnectRunning.load() || !m_bAutoReconnect)
            {
                LOGI("[RECONN] reconnect cancelled");
                break;
            }

            // Stop heartbeat from old connection
            stopHeartbeat();

            // Clean up old TcpSession before reconnecting
            // 先摘掉回调再 close: 否则 close() 内部的 handleClosed 会再触发一次 onClose
            // (重复 onDisconnected + 再次 startAutoReconnect)
            if (m_tcpSession)
            {
                m_tcpSession->clearHandlers();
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
                LOGW("[RECONN] reconnect attempt failed (failures={})",
                     m_reconnectPolicy.consecutiveFailures());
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
    // ── Multi-shard accumulation (requestAll) ─────────────
    // Check if this is a shard for a pending requestAll
    if (msg.cmd == kBsonRpcCmd) {
        std::shared_ptr<MultiAccum> accum;
        {
            std::lock_guard<std::mutex> lk(m_multiMutex);
            std::unordered_map<r_uint32, std::shared_ptr<MultiAccum> >::iterator it =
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
            if (resp.contains("status") && resp["status"].as<r_int32>() != 0) {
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
                bEnd = (resp["marker"].as<r_int32>() & 1) == 1;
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
        std::unordered_map<r_uint32, std::shared_ptr<XtRpcFuture> >::iterator it = m_pending.find(msg.seq);
        if (it != m_pending.end()) {
            // Response to our request
            std::shared_ptr<XtRpcFuture> future = it->second;

            // Check if it's a multi-response end marker
            if (msg.cmd == static_cast<r_uint16>(XtCmd::MultiRespEnd)) {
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
        std::unordered_map<r_uint16, XtSubCallbackFunc>::iterator it = m_subCallbacks.find(msg.cmd);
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

RpcFuturePtr XtRpcSession::requestInternal(r_uint16 cmd, ByteSpan payload,
                                            std::chrono::milliseconds timeout, bool multiResponse)
{
    if (!m_tcpSession || !m_tcpSession->isConnected())
        return nullptr;

    r_uint32 seq = m_nextSeq.fetch_add(1);

    IProtocolHandler* protoHandler = m_tcpSession->protocolHandler();

    std::shared_ptr<XtRpcFuture> future = std::make_shared<XtRpcFuture>(
        m_tcpSession->ioContext(), timeout);
    if (multiResponse)
        future->setMultiResponse(true);

    {
        std::lock_guard<std::mutex> lk(m_pendingMutex);
        m_pending[seq] = future;
    }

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

RpcFuturePtr XtRpcSession::request(r_uint16 cmd, ByteSpan payload,
                                   std::chrono::milliseconds timeout)
{
    return requestInternal(cmd, payload, timeout, false);
}

void XtRpcSession::notify(r_uint16 cmd, ByteSpan payload)
{
    if (!m_tcpSession || !m_tcpSession->isConnected())
        return;

    r_uint32 seq = m_nextSeq.fetch_add(1);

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

void XtRpcSession::push(r_uint16 cmd, ByteSpan payload)
{
    // Push is same as notify from server perspective
    notify(cmd, payload);
}

RpcFuturePtr XtRpcSession::subscribe(r_uint16 cmd, ByteSpan payload)
{
    // Use requestInternal with multiResponse=true — sets flag BEFORE
    // registering the pending future, avoiding the race where a response
    // arrives between request() and setMultiResponse(true).
    RpcFuturePtr future = requestInternal(cmd, payload,
        std::chrono::seconds(30), true);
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
    // Just store the handler — the actual TcpSession error handler
    // is set in setupCallbacks() and checks m_onError at call time.
    m_onError = std::move(h);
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
    if (resp.contains("status") && resp["status"].as<r_int32>() != 0)
        return jsoncons::json::object();

    // Return params
    if (resp.contains("params"))
        return resp["params"];
    return jsoncons::json::object();
}

RpcFuturePtr XtRpcSession::subscribe(const std::string& strFunc,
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

void XtRpcSession::notify(const std::string& strFunc,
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

std::vector<jsoncons::json> XtRpcSession::requestAll(const std::string& strFunc,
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
    r_uint32 seq = m_nextSeq.fetch_add(1);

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
