/**
 *  XtRpcSession.h — Xt RPC session (implements IRpcSession)
 *
 *  Wraps a TcpSession with Xt-specific RPC semantics:
 *  - request/response with sequence tracking
 *  - subscribe/unsubscribe
 *  - push (server → client)
 *  - notification (one-way)
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_XT_XTRPCSESSION_H__
#define __TKN_NET_XT_XTRPCSESSION_H__

#include "NetCommon.h"
#include "IRpcSession.h"
#include "IRpcDispatcher.h"
#include "IRpcFuture.h"
#include "TcpSession.h"
#include "XtRpcConfig.h"
#include "XtRpcTypes.h"
#include "XtNetCommand.h"
#include "ReconnectPolicy.h"

#include <jsoncons/json.hpp>
#include <jsoncons_ext/bson/bson.hpp>

#include <unordered_map>
#include <memory>
#include <mutex>
#include <atomic>
#include <functional>
#include <vector>
#include <condition_variable>
#include <thread>

namespace tkn::xt {

class XtProtocolHandler;

class DLL_TRANS_NET_XT XtRpcSession : public tkn::IRpcSession {
public:
    /// Default constructor (use connect() to establish connection)
    XtRpcSession();

    /// Constructor with pre-connected TcpSession
    explicit XtRpcSession(TcpSession::Ptr tcpSession);

    ~XtRpcSession() override;

    /// Set up callbacks on TcpSession (call after construction when using shared_ptr)
    void setupCallbacks();

    // ── Connection management ─────────────────────────────

    /// Connect to Xt server
    /// Initializes NetFactory if needed, creates TcpSession, sets up XtProtocolHandler
    /// @return true on success
    bool connect(std::string_view host, r_uint16 port);

    /// Disconnect and clean up
    void disconnect();

    // ── IRpcSession ───────────────────────────────────────

    void setDispatcher(std::shared_ptr<IRpcDispatcher> dispatcher) override;

    RpcFuturePtr request(r_uint16 cmd, ByteSpan payload,
        std::chrono::milliseconds timeout = std::chrono::seconds(30)) override;

    void notify(r_uint16 cmd, ByteSpan payload) override;
    void push(r_uint16 cmd, ByteSpan payload) override;
    RpcFuturePtr subscribe(r_uint16 cmd, ByteSpan payload) override;

    void setConnectedHandler(ConnectedHandler h) override;
    void setDisconnectedHandler(DisconnectedHandler h) override;
    void setErrorHandler(ErrorHandler h) override;

    // ── Xt-specific convenience ───────────────────────────

    /// Request using type-safe XtCmd
    RpcFuturePtr request(XtCmd cmd, ByteSpan payload,
        std::chrono::milliseconds timeout = std::chrono::seconds(30)) {
        return request(static_cast<r_uint16>(cmd), payload, timeout);
    }

    /// Notify using type-safe XtCmd
    void notify(XtCmd cmd, ByteSpan payload) {
        notify(static_cast<r_uint16>(cmd), payload);
    }

    /// Subscribe using type-safe XtCmd
    RpcFuturePtr subscribe(XtCmd cmd, ByteSpan payload) {
        return subscribe(static_cast<r_uint16>(cmd), payload);
    }

    // ── BSON convenience layer ───────────────────────────

    /// Xt BSON RPC command (matches old protocol NET_CMD_RPC = 3)
    static constexpr r_uint16 kBsonRpcCmd = 3;

    /// BSON RPC 请求（同步等待）
    /// 构建 {func, params} BSON，发送后等待响应，返回 params JSON
    jsoncons::json bsonRequest(const std::string& strFunc,
                               const jsoncons::json& params,
                               std::chrono::milliseconds timeout = std::chrono::seconds(30));

    /// BSON 订阅（多响应推送）
    /// 构建 {func, params} BSON，发送后每条响应解码为 JSON 并调用 callback
    /// @return 订阅 future（可用于超时检测）
    RpcFuturePtr bsonSubscribe(const std::string& strFunc,
                               const jsoncons::json& params,
                               std::function<void(const jsoncons::json&)> callback);

    /// BSON 通知（单向，无响应）
    void bsonNotify(const std::string& strFunc,
                    const jsoncons::json& params);

    /// BSON RPC 请求（多分片累积，同步等待）
    /// 服务器把大响应按 marker 分片发送（同 seq 多包，marker=0 继续 / marker=1 结束）。
    /// 本方法累积所有分片直到 marker=1（或无 marker 的单包），返回每个分片的 params JSON。
    /// 注意：每个分片是独立压缩的，调用方需自行解码并合并各分片数据。
    /// @return 各分片 params JSON 数组；超时或失败返回空数组
    std::vector<jsoncons::json> bsonRequestAll(const std::string& strFunc,
                                               const jsoncons::json& params,
                                               std::chrono::milliseconds timeout = std::chrono::seconds(30));

    // ── Accessors ─────────────────────────────────────────

    TcpSession::Ptr tcpSession() const { return m_tcpSession; }
    bool isConnected() const { return m_tcpSession && m_tcpSession->isConnected(); }

    /// Get the Xt protocol handler (for setting compress/encrypt)
    XtProtocolHandler* xtProtocolHandler() const;

private:
    void handleDecodedMessage(DecodedMessage msg);
    RpcFuturePtr requestInternal(r_uint16 cmd, ByteSpan payload,
                                 std::chrono::milliseconds timeout, bool multiResponse);

    /// 多分片累积状态（bsonRequestAll 用）
    struct MultiAccum {
        std::mutex mtx;
        std::condition_variable cv;
        std::vector<jsoncons::json> shards;  ///< 已累积的分片 params
        bool done{false};
        bool error{false};
    };

    TcpSession::Ptr                        m_tcpSession;
    std::shared_ptr<IRpcDispatcher>        m_dispatcher;

    // Pending requests: seq → future
    std::unordered_map<r_uint32, std::shared_ptr<class XtRpcFuture> > m_pending;
    std::mutex                             m_pendingMutex;
    std::atomic<r_uint32>             m_nextSeq{1};

    // Multi-shard accumulation: seq → state (bsonRequestAll)
    std::unordered_map<r_uint32, std::shared_ptr<MultiAccum> > m_multiAccum;
    std::mutex                             m_multiMutex;

    // Subscribe callbacks: cmd → callback
    std::unordered_map<r_uint16, XtSubCallbackFunc> m_subCallbacks;
    std::mutex                             m_subMutex;

    // Lifecycle handlers
    ConnectedHandler                      m_onConnected;
    DisconnectedHandler                   m_onDisconnected;
    ErrorHandler                          m_onError;

    // Heartbeat
    std::atomic<bool>                     m_heartbeatRunning{false};
    std::thread                           m_heartbeatThread;
    void startHeartbeat();
    void stopHeartbeat();

    // Auto-reconnect
    bool                                  m_bAutoReconnect{true};
    std::string                           m_host;
    r_uint16                         m_port{0};
    std::atomic<bool>                     m_reconnectRunning{false};
    std::thread                           m_reconnectThread;
    ReconnectPolicy                       m_reconnectPolicy;
    void startAutoReconnect();
    void stopAutoReconnect();
};

} // namespace tkn::xt

#endif // __TKN_NET_XT_XTRPCSESSION_H__
