/****************************************************************************
 *  @brief  ：Xt行情客户端 - 负责与外部Xt行情服务器交互
 *           网络层使用 net_xt 库 (tkn::xt::XtRpcSession + XtProtocolHandler)
 *           BSON 编解码使用 jsoncons, 兼容 XtServer 大端 12 字节包头协议
 *           整合自 XtServer 项目的交易日获取、合约列表获取、行情订阅等方法
 *  @author  hxp
 *  @date   : 2026.11.16
 *  @notices：
 *     - 1.0：从 XtServer 移植核心接口, 使用 jsoncons BSON + XtServer 线协议
 *     - 2.0：网络层下沉到 net_xt, CXtQuoteClient 只做业务集成
 ****************************************************************************/

#ifndef __TKSC_XTQUOTECLIENT_CXTQUOTECLIENT_H__
#define __TKSC_XTQUOTECLIENT_CXTQUOTECLIENT_H__

#include <utils/Template/CAutoSingletonT.h>
#include <utils/Func/commonFunc.h>
#include <utils/Func/CTypes.h>
#include <utils/Func/commonDef.h>
#include <Quote/tks_QuoteStructs_Def.h>
#include <quoter/QuoteFunc.h>
#include <Client/ClientManager/QuoteSourceTypes.h>
#include "CFutureMirrorDecoder.h"
#include <boost/signals2.hpp>
#include <functional>
#include <vector>
#include <set>
#include <unordered_map>

namespace tksc
{
    TK_CLS_PTR_DECL(CXtQuoteClientPrivate);

    /// 行情连接配置
    struct DLL_TRANS_XTQUOTECLIENT XtQuoteClientConfig
    {
        string strHost;         ///< 行情服务器地址
        r_int32    nPort;           ///< 行情服务器端口
        string strProxyHost;    ///< 代理行情服务器地址
        r_int32    nProxyPort;      ///< 代理行情服务器端口
        string strUser;         ///< 代理行情登录用户名
        string strPassword;     ///< 代理行情登录密码

        XtQuoteClientConfig() : nPort(0), nProxyPort(0) {}
    };

    /// Xt行情客户端
    /// 网络层基于 net_xt (tkn::xt::XtRpcSession + XtProtocolHandler)
    /// BSON 编解码使用 jsoncons, 兼容 XtServer 线协议
    /// 数据获取后统一写入 DataCenter/CInstrumentCenter
    ///
    /// 支持 XunTouQuoteMode 两种模式：
    ///   - XTQM_NORMAL      普通行情 (镜像, 拉取 L1 行情/合约/ETF)
    ///   - XTQM_CENTRALIZED 集中行情 (代理, connect 成功后自动 login, 拉取 K线)
    ///
    /// 去单例化：可实例化多个对象（CClientManager 同时持有 normal + centralized 两个实例）
    class DLL_TRANS_XTQUOTECLIENT CXtQuoteClient
    {
        TK_CLS_IMPL_DECL(CXtQuoteClientPrivate, CXtQuoteClient)
    public:
        explicit CXtQuoteClient(XunTouQuoteMode eMode = XTQM_NORMAL);
        virtual ~CXtQuoteClient();

        /// 当前模式
        XunTouQuoteMode mode() const;

        /// 初始化配置
        void setConfig(const XtQuoteClientConfig& config);

        /// 连接行情服务器
        /// 集中行情模式下，连接成功后自动发起 login
        /// @return true 成功, false 失败
        bool connect();

        /// 断开连接
        void disconnect();

        /// 是否已连接
        bool isConnected() const;

        /// 连接状态信号 (连接成功/断开时触发, 调用方线程)
        /// connectOnConnected: 若已连接则立即触发 slot
        boost::signals2::connection connectOnConnected(std::function<void()> slot);

        /// connectOnLogined: 集中行情登录成功后触发 (proxy模式专用)
        /// 若已登录则立即触发 slot
        boost::signals2::connection connectOnLogined(std::function<void()> slot);
        boost::signals2::connection connectOnDisconnected(std::function<void()> slot);

        /// 集中行情登录（普通行情无需调用）
        /// @return true 登录成功
        bool login();

        /// 集中行情是否已登录
        bool isLogined() const;

        /// 请求交易日历
        /// 获取指定市场的交易日列表，结果写入 CInstrumentCenter
        /// @param strMarket 市场代码 ("SH" / "SZ")
        /// @return true 成功
        bool requestTradeDates(const string& strMarket);

        /// 请求合约列表（股票列表）
        /// 获取指定市场全部合约信息，结果写入 CInstrumentCenter
        /// @param strMarket 市场代码
        /// @param nDate 交易日
        /// @return true 成功
        bool requestStockList(const string& strMarket, r_int64 nDate);

        /// 订阅 L1 全推行情 (对齐 demo subscribeMirrorQuoter)
        /// 通过 subscribeQuotesMirror RPC 订阅, 推送数据由 CMirrorDecoder 解码
        /// @param strMarket 市场代码
        /// @return true 成功
        bool subscribeMirrorQuoter(const string& strMarket);

        /// 退订 L1 全推行情
        /// @param strMarket 市场代码
        void unsubscribeMirrorQuoter(const string& strMarket);

        // ── 期货行情接口 (独立于股票, 互不影响) ────────────────────────

        /// 请求期货合约列表
        /// @param strMarket 期货市场代码 ("IF"/"SF"/"DF"/"ZF"/"INE"/"GF")
        /// @param nDate 交易日
        /// @return true 成功
        bool requestFutureList(const string& strMarket, r_int64 nDate);

        /// 订阅期货 L1 全推行情
        /// @param strMarket 期货市场代码
        /// @return true 成功
        bool subscribeFutureQuoter(const string& strMarket);

        /// 退订期货 L1 全推行情
        /// @param strMarket 期货市场代码
        void unsubscribeFutureQuoter(const string& strMarket);

        /// 连接期货价格变更信号
        boost::signals2::connection connectFuturePriceChanged(
            std::function<void(const vector<tks::CFutureInstrumentPricePtr>&)> slot);

        /// 请求ETF列表
        /// @param strMarket 市场代码
        /// @param nDate 交易日
        /// @return true 成功
        bool requestETFList(const string& strMarket, r_int64 nDate);

        // ── K线数据接口 (仅集中行情/proxy模式可用) ──────────────────────
        // 普通行情 (XTQM_NORMAL) 为镜像模式, 不支持K线; 以下方法仅 proxy 模式有效

        /// 请求日线数据 (proxy集中行情)
        /// 通过 requestByCount 拉取指定股票的日线K线, 结果写入 CInstrumentCenter
        /// @param strMarket 市场代码
        /// @param strCode 股票代码
        /// @param nStartDate 起始日期 (YYYYMMDD)
        /// @param nEndDate 结束日期 (YYYYMMDD)
        /// @return true 成功
        bool requestDailyKLine(const string& strMarket, const string& strCode,
                               r_int64 nStartDate, r_int64 nEndDate);

        /// 订阅分时K线推送 (proxy集中行情, 1分钟周期)
        /// 通过 subscribeByCount 订阅, 推送数据写入 CInstrumentCenter 并发射信号
        /// @param strMarket 市场代码
        /// @param strCode 股票代码
        /// @return true 成功
        bool subscribeTimeShareKLine(const string& strMarket, const string& strCode);

        /// 退订分时K线推送
        /// @param strMarket 市场代码
        /// @param strCode 股票代码
        void unsubscribeTimeShareKLine(const string& strMarket, const string& strCode);

        /// 订阅日线K线推送 (proxy集中行情, 1天周期)
        /// 通过 subscribeByCount 订阅, 服务器先推历史日线, 后续推送增量
        /// @param strMarket 市场代码
        /// @param strCode 股票代码
        /// @return true 成功
        bool subscribeDailyKLine(const string& strMarket, const string& strCode);

        /// 退订日线K线推送
        void unsubscribeDailyKLine(const string& strMarket, const string& strCode);

        /// 交易日切换后重新订阅分时K线 (使用新交易日作为 startTime)
        void resubscribeTimeShare();

        /// 订阅全市场日线K线推送 (proxy集中行情)
        /// stock=XXXXXX 全市场, period=1天, 推送增量日线写入 CInstrumentCenter
        /// @param strMarket 市场代码
        /// @return true 成功
        bool subscribeAllDailyKLine(const string& strMarket);

        /// 连接分时K线变更信号 (收到分时推送时触发)
        /// slot 参数: (strMarket, strCode, klines)
        boost::signals2::connection connectTimeShareKLine(
            std::function<void(const string&, const string&,
                               const vector<tks::CTimeShareKLinePtr>&)> slot);

        /// 初始化入口 - 连接后调用，依次请求交易日、合约列表、行情
        void init();

    private:
        // ── 期货订阅状态 (独立于股票) ──
        set<string>                                   m_subscribedFutureMarkets;
        unordered_map<string, boost::shared_ptr<CFutureMirrorDecoder>>   m_futureMirrorDecoders;
        tku::RWMutex                                    m_futureDecoderMutex;
        boost::signals2::signal<void(const vector<tks::CFutureInstrumentPricePtr>&)> m_sigFuturePriceChanged;

        /// 断线重连后重新订阅 (基于已跟踪的订阅状态重发订阅请求)
        void resubscribeAll();
    };
}

#endif // __TKSC_XTQUOTECLIENT_CXTQUOTECLIENT_H__
