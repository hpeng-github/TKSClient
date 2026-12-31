#include "CXtQuoteClient.h"
#include "CMirrorDecoder.h"
#include "XtDataDecoder.h"
#include "XtMetaDef.h"
#include <DataCenter/CInstrumentCenter.h>
#include <DataCenter/CQuotePriceCenter.h>
#include <Quote/tks_QuoteStructs.h>
#include <filesystem>
#include <fstream>
#include <jsoncons/json.hpp>
#include <limits>
#include <net_xt/rpc/XtRpcDispatcher.h>
#include <net_xt/rpc/XtRpcSession.h>
#include <quoter/QuoteFunc.h>
#include <quoter/SecurityClassifier.h>
#include <unordered_map>
#include <unordered_set>
#include <utils/Concurrency/CExecutorHub.h>
#include <utils/Func/STLHelper.h>
#include <utils/Log/CLogCenter.h>
#include <utils/Template/CAutoSingletonT.hpp>

// ── jsoncons convenience alias ──────────────────────────────────────────
using json = jsoncons::json;

// ── XtServer 行情协议常量见 XtMetaDef.h ─────────────────────────────────
namespace
{
    // L1 订阅字段 (对齐 demo CNewQuoterClient::subscribeMirrorQuoter FIELD_ALL_BID_ASK)
    //
    // 盘口五档说明:
    //   NewMirror 格式下, 字段 "d" 的 packSize=4, 服务器将 [bidP, askP, bidV, askV] × N档
    //   打包到 "d" 单个 p4delta 列中返回 (N = subscribeQuotesMirror 请求的 count 参数, 此处=5)。
    //   CMirrorDecoder::applyFields 对 "d" 做交错解包, 一次提取五档买卖价量共 20 个值。
    //   因此只需订阅 "d", 无需单独订阅 "e"/"f"/"g" (旧 3000 格式的分离字段)。
    //   参考: NewMirrorDataDef.cpp NewMirrorQuoterL1::getFieldPackSize("d")=4
    //         NewMirrorQuoterL1::appendFieldByVec 对 "d" 的解包逻辑
    //
    // 委比/委差/换手率说明:
    //   "113"/"114"/"122" 是 L1_QUOTE (metaId=3000) BSON 请求字段, 非 NewMirror 订阅字段。
    //   NewMirror mapCodefield 只注册单字符字段 "0"~"z", 服务器不推送多数字段。
    //   委比/委差由 CMirrorDecoder::applyFields 用五档买卖量本地计算, 不需要订阅。
    //   换手率由 UI 层用 成交量/流通股本 本地计算 (CInstantQuoteParts.cpp)。
    const char* L1_FIELDS[] = {
        XT_MQ_FIELD_LAST_PRICE,       // 当前价
        XT_MQ_FIELD_VOLUME,           // 成交总量
        XT_MQ_FIELD_AVG_PRICE,        // 均价 (全量快照amount主要来源)
        XT_MQ_FIELD_OPEN_INT,         // 持仓量
        XT_MQ_FIELD_PRE_SETTLE,       // 昨结算
        XT_MQ_FIELD_TRADE_COUNT,      // 成交笔数
        XT_MQ_FIELD_PE2,              // 动态市盈率
        XT_MQ_FIELD_OPEN,             // 开盘价
        XT_MQ_FIELD_HIGH,             // 最高价
        XT_MQ_FIELD_LOW,              // 最低价
        XT_MQ_FIELD_SETTLE,           // 今结算
        XT_MQ_FIELD_PRE_CLOSE,        // 前收盘
        XT_MQ_FIELD_BID_PRICE,        // "d" 盘口五档 (NewMirror packSize=4: 打包[bidP,askP,bidV,askV]×5档)
        XT_MQ_FIELD_STATUS,           // 证券状态
        XT_MQ_FIELD_AMOUNT_DIFF,      // 成交额差
        XT_MQ_FIELD_PRICE_EX,         // 综合成交最新价
        XT_MQ_FIELD_VOLUME_EX,        // 综合成交成交量
        XT_MQ_FIELD_AMOUNT_EX,        // 综合成交成交额
        XT_MQ_FIELD_RAW_VOLUME,       // 原始成交总量
        XT_MQ_FIELD_EST_SETTLE,       // 估结算
        XT_MQ_FIELD_EST_SETTLE1,      // 估结算1
        XT_MQ_FIELD_EXCHANGE_TIME,    // 交易所时间
    };

    /// Convert millisecond timestamp to YYYYMMDD integer (Beijing time)
    r_int32 msToDate(r_int64 ms)
    {
        // Add 8 hours for Beijing timezone, then convert to date
        std::time_t seconds = static_cast<std::time_t>((ms / 1000) + 8 * 3600);
        std::tm tm{};
        gmtime_s(&tm, &seconds);
        return (tm.tm_year + 1900) * 10000
             + (tm.tm_mon + 1) * 100
             + tm.tm_mday;
    }

    /// Convert YYYYMMDD date integer to millisecond timestamp
    r_int64 dateToMs(r_int64 date)
    {
        r_int32 nYear  = static_cast<r_int32>(date / 10000);
        r_int32 nMonth = static_cast<r_int32>((date / 100) % 100);
        r_int32 nDay   = static_cast<r_int32>(date % 100);

        std::tm tm{};
        tm.tm_year = nYear - 1900;
        tm.tm_mon  = nMonth - 1;
        tm.tm_mday = nDay;
        tm.tm_hour = 0;
        tm.tm_min  = 0;
        tm.tm_sec  = 0;
        // mktime uses local time (Beijing on server), subtract 8h for UTC
        std::time_t t = std::mktime(&tm);
        return static_cast<r_int64>(t) * 1000;
    }

    /// Dispatcher for unmatched server notifications (e.g. trade_date_changed)
    class TradeDateDispatcher : public tkn::xt::XtRpcDispatcher
    {
    public:
        std::function<void(const tkn::DecodedMessage&)> onUnmatched;
        void dispatch(const tkn::DecodedMessage& msg, tkn::TcpSessionPtr) override
        {
            if (onUnmatched) onUnmatched(msg);
        }
    };
}

namespace tksc
{
    /************************************************************************/
    /* class CXtQuoteClientPrivate                                         */
    /************************************************************************/
    class CXtQuoteClientPrivate
    {
    public:
        CXtQuoteClientPrivate(CXtQuoteClient* _this)
            : impl(_this)
            , m_eMode(XTQM_NORMAL)
            , m_bConnected(false)
            , m_bLogined(false)
        {

        }

        CXtQuoteClient*       impl;
        XunTouQuoteMode       m_eMode;
        XtQuoteClientConfig   m_config;
        bool                  m_bConnected;
        bool                  m_bLogined;
        std::chrono::steady_clock::time_point m_tLastDisconnectLog;

        // ── 连接状态信号 ──────────────────────────────────────────────
        boost::signals2::signal<void()> m_sigConnected;
        boost::signals2::signal<void()> m_sigDisconnected;
        boost::signals2::signal<void()> m_sigLogined;

        // ── Network layer (managed by XtRpcSession) ──────────────────
        std::unique_ptr<tkn::xt::XtRpcSession> m_session;
        std::shared_ptr<TradeDateDispatcher>   m_tradeDateDispatcher;

        // decodeShards 解码缓存 (单线程调用, 无需加锁)
        json m_lastDecoded;

        set<string> m_subscribedMarkets;
        // 保护 m_subscribed* 订阅集合: 订阅/退订在 POOL_DATA_INIT 多线程上执行,
        // 且 UI/断线重连线程会读写这些集合, 无锁并发 insert/erase 会破坏红黑树导致崩溃
        std::mutex  m_subMutex;

        // ── K线订阅跟踪 ──────────────────────────────────────────────
        set<string> m_subscribedTimeShare;   // key = "market:code"
        set<string> m_subscribedDaily;       // key = "market:code"
        set<string> m_subscribedAllDaily;    // key = market
        boost::signals2::signal<void(const string&, const string&,
                                     const vector<tks::CTimeShareKLinePtr>&)> m_sigTimeShareKLine;

        // Price cache for incremental updates
        unordered_map<r_uint64, tks::CStockInstrumentPricePtr> m_priceCache;
        tku::RWMutex m_priceMutex;

        // Mirror decoder per market (handles B/T push format)
        unordered_map<string, boost::shared_ptr<CMirrorDecoder> > m_mirrorDecoders;
        tku::RWMutex m_decoderMutex;

        // ── 断线通知(幂等) ───────────────────────────────────────────
        // error 与 close 回调可能先后到达(如超时: 先 handleError 再 handleClosed),
        // 统一由本函数做状态翻转并只发一次 sigDisconnected, 避免提前置位把信号吞掉
        void onConnectionLost(std::error_code ec)
        {
            if (!m_bConnected)
                return;
            m_bConnected = false;
            m_bLogined = false;  // Reset login state, will re-login on reconnect
            // 节流: 状态没变化时1分钟只打一次日志
            std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
            if (!(m_tLastDisconnectLog.time_since_epoch().count() > 0 &&
                  std::chrono::duration_cast<std::chrono::seconds>(now - m_tLastDisconnectLog).count() < 60))
            {
                LOGW("[CONN] disconnected: mode={}, ec={}/{}",
                     m_eMode == XTQM_CENTRALIZED ? "centralized" : "normal",
                     ec.value(), ec.category().name());
                m_tLastDisconnectLog = now;
            }
            m_sigDisconnected();
        }

        // ── 集中行情登录 (参考 CPyProxyQuoteClient::loginToProxy) ────────
        // SHA1+hex 加密密码, 发送 login RPC, 设置 m_bLogined
        bool doLogin()
        {
            if (!m_bConnected || m_eMode != XTQM_CENTRALIZED)
                return false;
            if (m_config.strUser.empty())
                return false;

            LOGI("[CONN] doLogin: user={}, passwordLen={}",
                 m_config.strUser, m_config.strPassword.size());

            // SHA1+hex 加密密码
            QByteArray sha1 = QCryptographicHash::hash(
                QByteArray::fromStdString(m_config.strPassword),
                QCryptographicHash::Sha1);
            std::string strEncPass = sha1.toHex().toStdString();

            // 构造 login 参数: cmd=0, user, pass, clientip, clientmac, clientprocessid
            json params;
            params["cmd"] = 0;
            params["user"] = m_config.strUser;
            params["pass"] = strEncPass;
            params["clientip"] = "127.0.0.1";
            params["clientmac"] = "";
            params["clientprocessid"] = static_cast<r_int32>(QCoreApplication::applicationPid());

            // 发送 login RPC (10s 超时)
            json resp = m_session->bsonRequest("login", params, std::chrono::seconds(10));
            if (resp.empty())
            {
                LOGW("[CONN] doLogin: bsonRequest returned empty (timeout or error)");
                return false;
            }

            r_int32 nResult = -1;
            if (resp.contains("result"))
                nResult = resp["result"].as<r_int32>();

            if (nResult == XT_RESULT_SUCCESS) // RESULT_SUCCESS
            {
                m_bLogined = true;
                return true;
            }

            LOGW("[CONN] doLogin: server rejected login, result={}", nResult);
            return false;
        }

        // ── 解码多分片响应并合并 "C" 数组 ─────────────────────────────
        // 每个分片是独立 p4delta 压缩的, 逐片解码后把 "C" 数组合并
        // 单分片直接返回; 多分片用字符串拼接合并 (jsoncons array push_back 是 O(n), 避免 O(n²))
        // @param bUseDecodeRows true=行式 BSON (ETF), false=列式 p4delta (stock list)
        // @return 合并后的 JSON (含 "C" 数组); 失败返回空 object
        json decodeShards(const std::vector<json>& shards, bool bUseDecodeRows = false)
        {
            // 解码单个分片, 返回其 "C" 数组 (无则 null)
            std::function<const json*(const json&)> decodeContent =
                [this, bUseDecodeRows](const json& shard) -> const json*
            {
                if (shard.empty())
                    return nullptr;

                if (shard.contains(XT_RSP_ZLIB))
                {
                    m_lastDecoded = bUseDecodeRows
                        ? XtDataDecoder::decodeRows(shard)
                        : XtDataDecoder::decode(shard);
                    if (m_lastDecoded.empty() || !m_lastDecoded.contains(XT_RSP_CONTENT))
                        return nullptr;
                    return &m_lastDecoded[XT_RSP_CONTENT];
                }

                if (shard.contains(XT_RSP_CONTENT) && shard[XT_RSP_CONTENT].is_array())
                    return &shard[XT_RSP_CONTENT];
                return nullptr;
            };

            // 单分片: 直接返回解码结果 (move, 避免拷贝)
            if (shards.size() == 1)
            {
                const json* pContent = decodeContent(shards[0]);
                if (pContent == nullptr)
                    return json::object();
                return std::move(m_lastDecoded);
            }

            // 多分片: 字符串拼接合并 "C" 数组
            std::string strMerged = "[";
            bool bAny = false;
            for (const json& shard : shards)
            {
                const json* pContent = decodeContent(shard);
                if (pContent == nullptr || !pContent->is_array())
                    continue;

                std::string strArr;
                pContent->dump(strArr);
                // strArr 形如 "[...]", 去掉首尾括号
                if (strArr.size() >= 2)
                {
                    if (bAny)
                        strMerged += ",";
                    strMerged += strArr.substr(1, strArr.size() - 2);
                    bAny = true;
                }
            }
            strMerged += "]";

            if (!bAny)
                return json::object();

            json result = json::object();
            result[XT_RSP_CONTENT] = json::parse(strMerged);
            return result;
        }

        // ── 带耗时的多分片请求 + 解码 ─────────────────────────────────
        // 分别计时 requestAll (网络等待) 和 decodeShards (解码合并),
        // 便于定位瓶颈。返回合并后的 JSON; 失败返回空 object。
        // @param strLabel 日志标签 (用于区分不同业务请求)
        json requestAllAndDecode(const char* strLabel, const char* strFunc, const json& params)
        {
            using clock = std::chrono::steady_clock;

            clock::time_point t0 = clock::now();
            std::vector<json> resp = m_session->requestAll(strFunc, params);
            clock::time_point t1 = clock::now();
            if (resp.empty())
            {
                LOGI("[DATA] {}: net={}ms shards=0 (empty)",
                     strLabel,
                     std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count());
                return json::object();
            }

            json merged = decodeShards(resp);
            clock::time_point t2 = clock::now();
            if (merged.empty())
            {
                LOGI("[DATA] {}: net={}ms decode={}ms shards={} (decode empty)",
                     strLabel,
                     std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count(),
                     std::chrono::duration_cast<std::chrono::milliseconds>(t2 - t1).count(),
                     resp.size());
                return json::object();
            }

            LOGI("[DATA] {}: net={}ms decode={}ms shards={} rows={}",
                 strLabel,
                 std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count(),
                 std::chrono::duration_cast<std::chrono::milliseconds>(t2 - t1).count(),
                 resp.size(),
                 merged.contains(XT_RSP_CONTENT) ? merged[XT_RSP_CONTENT].size() : 0);
            return merged;
        }

        // ── 快速路径: 多分片请求 + 列式解码 (跳过 JSON 行式中转) ───────
        // 仅解压 stock_list 所需的 9 个字段, 直接填 CStockInstrumentDetail,
        // 避免 decodeFields pass2 构造 26765 行 JSON 的开销
        bool requestStockListFast(const char* strLabel, const char* strFunc,
            const json& params, const string& strMarket,
            unordered_map<r_uint64, tks::CStockInstrumentDetailPtr>& instruments)
        {
            using clock = std::chrono::steady_clock;

            static const std::unordered_set<std::string> kStockListFields = {
                XT_FIELD_STOCK_CODE,         XT_FIELD_STOCK_NAME,
                XT_FIELD_STOCK_LAST_CLOSE,   XT_FIELD_STOCK_UP_STOP,
                XT_FIELD_STOCK_DN_STOP,      XT_FIELD_STOCK_TOTAL_VOLUMN,
                XT_FIELD_STOCK_FLOAT_VOLUMN, XT_FIELD_STOCK_OPEN_DATE,
                XT_FIELD_STOCK_SUSPEND
            };

            clock::time_point t0 = clock::now();
            std::vector<json> resp = m_session->requestAll(strFunc, params);
            clock::time_point t1 = clock::now();
            if (resp.empty())
            {
                LOGI("[DATA] {}: net={}ms shards=0 (empty)",
                     strLabel,
                     std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count());
                return false;
            }

            r_uint32 nTotalRows = 0;
            clock::time_point tDecode = clock::now();
            for (const json& shard : resp)
            {
                if (shard.empty())
                    continue;

                std::unordered_map<std::string, XtDataDecoder::DecodedColumn> columns =
                    XtDataDecoder::decodeColumnsFiltered(shard, kStockListFields);
                if (columns.empty())
                    continue;

                std::unordered_map<std::string, XtDataDecoder::DecodedColumn>::iterator itCode = columns.find(XT_FIELD_STOCK_CODE);
                if (itCode != columns.end())
                    nTotalRows += itCode->second.rowCount();

                fillInstrumentsFromColumns(strMarket, columns, instruments);
            }
            clock::time_point t2 = clock::now();

            LOGI("[DATA] {}: net={}ms decode={}ms shards={} rows={}",
                 strLabel,
                 std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count(),
                 std::chrono::duration_cast<std::chrono::milliseconds>(t2 - tDecode).count(),
                 resp.size(), nTotalRows);

            return nTotalRows > 0;
        }

        // ── Parse trade dates from response params ────────────────────
        bool parseTradeDates(const json& params, set<r_int64>& dates)
        {
            if (!params.contains(XT_RSP_CONTENT))
                return false;

            const json& content = params[XT_RSP_CONTENT];
            if (!content.is_array())
                return false;

            // 直接遍历成员取 "G" (jsoncons 的 contains/operator[] 是 O(log n), 8766 行下很慢)
            for (std::size_t i = 0; i < content.size(); ++i)
            {
                const json& elem = content[i];
                if (!elem.is_object())
                    continue;

                for (const json::key_value_type& member : elem.object_range())
                {
                    if (member.key() == XT_FIELD_TRADE_DATE)
                    {
                        // G 是秒级时间戳 (交易日 timetag 精度 1000, 按秒存储)
                        r_int64 timeTag = member.value().as<r_int64>();
                        r_int32 date = msToDate(timeTag * 1000);
                        if (date > 0)
                            dates.insert(date);
                        break;
                    }
                }
            }
            return !dates.empty();
        }

        // ── Parse stock list from response params ─────────────────────
        bool parseStockList(const string& strMarket, const json& params,
                            unordered_map<r_uint64, tks::CStockInstrumentDetailPtr>& instruments)
        {
            const json* pContent = nullptr;
            if (params.contains(XT_RSP_CONTENT) && params[XT_RSP_CONTENT].is_array())
            {
                pContent = &params[XT_RSP_CONTENT];
            }
            else if (params.is_object())
            {
                pContent = &params;
            }

            if (!pContent)
                return false;

            if (pContent->is_array())
            {
                for (std::size_t i = 0; i < pContent->size(); ++i)
                {
                    parseStockElement(strMarket, (*pContent)[i], instruments);
                }
            }
            else if (pContent->is_object())
            {
                for (const json::key_value_type& member : pContent->object_range())
                {
                    if (member.value().is_object())
                        parseStockElement(strMarket, member.value(), instruments);
                }
            }

            return !instruments.empty();
        }

        void parseStockElement(const string& strMarket, const json& elem,
                               unordered_map<r_uint64, tks::CStockInstrumentDetailPtr>& instruments)
        {
            if (!elem.is_object())
                return;

            string strCode;
            string strName;
            double dPrevClose   = 0;
            double dLimitUp     = 0;
            double dLimitDown   = 0;
            double dTotalVolume = 0;
            double dFloatVolume = 0;
            r_int32 nIpoDate    = 0;
            r_int32 nSuspend    = 0;

            for (const json::key_value_type& member : elem.object_range())
            {
                r_int32 nField = atoi(member.key().c_str());
                switch (nField)
                {
                case XT_STOCK_FIELD_CODE:
                    {
                        if (member.value().is<r_int64>())
                        {
                            r_int32 code = member.value().as<r_int32>();
                            char buf[8];
                            snprintf(buf, sizeof(buf), "%06d", code);
                            strCode = buf;
                        }
                        else if (member.value().is_string())
                        {
                            strCode = member.value().as<std::string>();
                        }
                    }
                    break;
                case XT_STOCK_FIELD_NAME:
                    if (member.value().is_string())
                        strName = member.value().as<std::string>();
                    break;
                case XT_STOCK_FIELD_LAST_CLOSE:
                    dPrevClose = member.value().as<double>();
                    break;
                case XT_STOCK_FIELD_UP_STOP:
                    dLimitUp = member.value().as<double>();
                    break;
                case XT_STOCK_FIELD_DN_STOP:
                    dLimitDown = member.value().as<double>();
                    break;
                case XT_STOCK_FIELD_TOTAL_VOL:
                    dTotalVolume = member.value().as<double>();
                    break;
                case XT_STOCK_FIELD_FLOAT_VOL:
                    dFloatVolume = member.value().as<double>();
                    break;
                case XT_STOCK_FIELD_OPEN_DATE:
                    if (member.value().is_string())
                    {
                        string dateStr = member.value().as<std::string>();
                        nIpoDate = atoi(dateStr.c_str());
                    }
                    else if (member.value().is_int64())
                    {
                        nIpoDate = member.value().as<r_int32>();
                    }
                    break;
                case XT_STOCK_FIELD_SUSPEND:
                    nSuspend = member.value().as<r_int32>();
                    break;
                default:
                    break;
                }
            }

            if (strCode.empty())
                return;

            r_uint64 uKey = tkq::stockHash(strMarket, strCode);
            tks::CStockInstrumentDetailPtr ptrIns = boost::make_shared<tks::CStockInstrumentDetail>();
            ptrIns->m_stock.m_strExchangeID     = strMarket;
            ptrIns->m_stock.m_strInstrumentID   = strCode;
            ptrIns->m_stock.m_strInstrumentName = strName;
            ptrIns->m_dPrevClosePrice           = dPrevClose;
            ptrIns->m_dLimitUpPrice             = dLimitUp;
            ptrIns->m_dLimitDownPrice           = dLimitDown;
            ptrIns->m_dTotalVolume              = dTotalVolume;
            ptrIns->m_dFloatVolume              = dFloatVolume;
            ptrIns->m_nIpoDate                  = nIpoDate;
            ptrIns->m_nSuspend                  = nSuspend;
            ptrIns->m_stock.m_uSecurityID           = tkq::classify(strMarket, strCode);

            instruments[uKey] = ptrIns;
        }

        // ── 快速路径: 从列数据直接填 CStockInstrumentDetail ─────────────────
        void fillInstrumentsFromColumns(const string& strMarket,
            const std::unordered_map<std::string, XtDataDecoder::DecodedColumn>& columns,
            unordered_map<r_uint64, tks::CStockInstrumentDetailPtr>& instruments)
        {
            std::function<const XtDataDecoder::DecodedColumn*(const char*)> findCol = [&](const char* fieldName) -> const XtDataDecoder::DecodedColumn* {
                std::unordered_map<std::string, XtDataDecoder::DecodedColumn>::const_iterator it = columns.find(fieldName);
                return (it != columns.end()) ? &it->second : nullptr;
            };

            const XtDataDecoder::DecodedColumn* pCode      = findCol(XT_FIELD_STOCK_CODE);
            const XtDataDecoder::DecodedColumn* pName      = findCol(XT_FIELD_STOCK_NAME);
            const XtDataDecoder::DecodedColumn* pLastClose = findCol(XT_FIELD_STOCK_LAST_CLOSE);
            const XtDataDecoder::DecodedColumn* pUpStop    = findCol(XT_FIELD_STOCK_UP_STOP);
            const XtDataDecoder::DecodedColumn* pDnStop    = findCol(XT_FIELD_STOCK_DN_STOP);
            const XtDataDecoder::DecodedColumn* pTotalVol  = findCol(XT_FIELD_STOCK_TOTAL_VOLUMN);
            const XtDataDecoder::DecodedColumn* pFloatVol  = findCol(XT_FIELD_STOCK_FLOAT_VOLUMN);
            const XtDataDecoder::DecodedColumn* pOpenDate  = findCol(XT_FIELD_STOCK_OPEN_DATE);
            const XtDataDecoder::DecodedColumn* pSuspend   = findCol(XT_FIELD_STOCK_SUSPEND);

            if (!pCode)
                return;

            r_uint32 nRowCount = pCode->rowCount();

            // 诊断: 列出所有找到的列和前3行的值 (disabled - too verbose for production)
            // LOGI("requestStockListFast: columns found: code={} name={} lastClose={} upStop={} dnStop={} totalVol={} floatVol={} openDate={} suspend={} rows={}",
            //      pCode ? "Y" : "N", pName ? "Y" : "N", pLastClose ? "Y" : "N",
            //      pUpStop ? "Y" : "N", pDnStop ? "Y" : "N",
            //      pTotalVol ? "Y" : "N", pFloatVol ? "Y" : "N",
            //      pOpenDate ? "Y" : "N", pSuspend ? "Y" : "N", nRowCount);
            if (pLastClose || pUpStop || pDnStop)
            {
                for (r_uint32 i = 0; i < nRowCount && i < 3; ++i)
                {
                    string strCode;
                    if (pCode->isStringType())
                        strCode = pCode->getString(i);
                    else
                    {
                        char buf[8];
                        snprintf(buf, sizeof(buf), "%06d", pCode->getInt(i));
                        strCode = buf;
                    }
                    double dRaw = pLastClose ? pLastClose->getDouble(i) : 0;
                    double dPrec = (tku::isGreater(dRaw, 100000.0)) ? 1000.0 : 100.0;
                    double dUpChg = pUpStop ? pUpStop->getDouble(i) : 0;
                    double dDnChg = pDnStop ? pDnStop->getDouble(i) : 0;
                }
            }

            for (r_uint32 i = 0; i < nRowCount; ++i)
            {
                // 提取股票代码 (INT32 -> %06d 格式化; STRING -> 直接取)
                string strCode;
                if (pCode->isStringType())
                    strCode = pCode->getString(i);
                else
                {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "%06d", pCode->getInt(i));
                    strCode = buf;
                }

                if (strCode.empty())
                    continue;

                string strName       = (pName && pName->isStringType()) ? pName->getString(i) : "";
                // 服务端价格存储为整数, 需要按精度缩放
                // 股票精度: 0.01元 (÷100); 指数精度: 0.001 (÷1000)
                // 字段5/6存的是涨跌停变动额(±10%前收), 不是涨停价本身
                double dPrevCloseRaw = pLastClose ? pLastClose->getDouble(i) : 0;
                double dLimitUpChg   = pUpStop    ? pUpStop->getDouble(i)    : 0;
                double dLimitDnChg   = pDnStop    ? pDnStop->getDouble(i)    : 0;
                // 按证券分类判断精度: 股票/优先股÷100, 其他÷1000
                tkq::TKSecuClass secID = tkq::classify(strMarket, strCode);
                tkq::SecurityType secType(secID);
                tkq::SecurityType::MajorKind mk = static_cast<tkq::SecurityType::MajorKind>(secType.majorKind());
                r_int32 nPrecision = (mk == tkq::SecurityType::MAJOR_KIND_STOCK || mk == tkq::SecurityType::MAJOR_KIND_PREFERRED)
                                   ? PRICE_PRECISION_STOCK : PRICE_PRECISION_OTHER;
                double dPrecision = static_cast<double>(nPrecision);
                double dPrevClose = dPrevCloseRaw / dPrecision;
                // 涨停价 = (前收原始值 + 变动额) / 精度; 跌停价 = (前收原始值 - 变动额) / 精度
                double dLimitUp   = (dPrevCloseRaw + dLimitUpChg) / dPrecision;
                double dLimitDown = (dPrevCloseRaw - dLimitDnChg) / dPrecision;
                double dTotalVolume  = pTotalVol  ? pTotalVol->getDouble(i)  : 0;
                double dFloatVolume  = pFloatVol  ? pFloatVol->getDouble(i)  : 0;

                r_int32 nIpoDate = 0;
                if (pOpenDate)
                {
                    if (pOpenDate->isStringType())
                        nIpoDate = atoi(pOpenDate->getString(i).c_str());
                    else
                        nIpoDate = pOpenDate->getInt(i);
                }

                r_int32 nSuspend = pSuspend ? pSuspend->getInt(i) : 0;

                r_uint64 uKey = tkq::stockHash(strMarket, strCode);
                tks::CStockInstrumentDetailPtr ptrIns = boost::make_shared<tks::CStockInstrumentDetail>();
                ptrIns->m_stock.m_strExchangeID     = strMarket;
                ptrIns->m_stock.m_strInstrumentID   = strCode;
                ptrIns->m_stock.m_strInstrumentName = strName;
                ptrIns->m_dPrevClosePrice           = dPrevClose;
                ptrIns->m_dLimitUpPrice             = dLimitUp;
                ptrIns->m_dLimitDownPrice           = dLimitDown;
                ptrIns->m_dTotalVolume              = dTotalVolume;
                ptrIns->m_dFloatVolume              = dFloatVolume;
                ptrIns->m_nIpoDate                  = nIpoDate;
                ptrIns->m_nSuspend                  = nSuspend;
                ptrIns->m_nPrecision                = nPrecision;
                ptrIns->m_stock.m_uSecurityID           = tkq::classify(strMarket, strCode);

                instruments[uKey] = ptrIns;
            }
        }

        // ── 快速路径: 从列数据直接填 CFutureInstrumentDetail (期货合约) ──
        void fillFutureInstrumentsFromColumns(const string& strMarket,
            const std::unordered_map<std::string, XtDataDecoder::DecodedColumn>& columns,
            unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr>& instruments)
        {
            // 期货期权市场码映射到父级交易所 (IFO→IF, SFO→SF, DFO→DF)
            // setFutureInstruments 按 m_strExchangeID 分桶 MERGE, 不会覆盖已有期货
            const char* pEffMarket = optionMarketToParent(strMarket);
            const string& strEffMarket = pEffMarket ? string(pEffMarket) : strMarket;

            std::function<const XtDataDecoder::DecodedColumn*(const char*)> findCol = [&](const char* fieldName) -> const XtDataDecoder::DecodedColumn* {
                std::unordered_map<std::string, XtDataDecoder::DecodedColumn>::const_iterator it = columns.find(fieldName);
                return (it != columns.end()) ? &it->second : nullptr;
            };

            const XtDataDecoder::DecodedColumn* pCode       = findCol(XT_FIELD_STOCK_CODE);
            const XtDataDecoder::DecodedColumn* pName       = findCol(XT_FIELD_STOCK_NAME);
            const XtDataDecoder::DecodedColumn* pLastClose  = findCol(XT_FIELD_STOCK_LAST_CLOSE);
            const XtDataDecoder::DecodedColumn* pLastSettle = findCol(XT_FIELD_STOCK_LAST_SETTLE);
            const XtDataDecoder::DecodedColumn* pUpStop     = findCol(XT_FIELD_STOCK_UP_STOP);
            const XtDataDecoder::DecodedColumn* pDnStop     = findCol(XT_FIELD_STOCK_DN_STOP);
            const XtDataDecoder::DecodedColumn* pLastOI     = findCol(XT_FIELD_STOCK_LAST_OPEN_INT);
            const XtDataDecoder::DecodedColumn* pVolMult    = findCol(XT_FIELD_FUTURE_VOL_MULT);
            const XtDataDecoder::DecodedColumn* pDelivYear  = findCol(XT_FIELD_FUTURE_DELIV_YEAR);
            const XtDataDecoder::DecodedColumn* pDelivMonth = findCol(XT_FIELD_FUTURE_DELIV_MONTH);
            const XtDataDecoder::DecodedColumn* pDelivDay   = findCol(XT_FIELD_FUTURE_DELIV_DAY);
            const XtDataDecoder::DecodedColumn* pExpireDate = findCol(XT_FIELD_FUTURE_EXPIRE_DATE);
            const XtDataDecoder::DecodedColumn* pTickSize   = findCol(XT_FIELD_FUTURE_TICK_SIZE);
            const XtDataDecoder::DecodedColumn* pVariety    = findCol(XT_FIELD_FUTURE_VARIETY);
            const XtDataDecoder::DecodedColumn* pVarietyNm  = findCol(XT_FIELD_FUTURE_VARIETY_NAME);
            const XtDataDecoder::DecodedColumn* pLongMargin = findCol(XT_FIELD_FUTURE_LONG_MARGIN);
            const XtDataDecoder::DecodedColumn* pShortMargin= findCol(XT_FIELD_FUTURE_SHORT_MARGIN);
            const XtDataDecoder::DecodedColumn* pMain       = findCol(XT_FIELD_FUTURE_MAIN);
            const XtDataDecoder::DecodedColumn* pRecent     = findCol(XT_FIELD_FUTURE_RECENT);
            const XtDataDecoder::DecodedColumn* pNight      = findCol(XT_FIELD_FUTURE_NIGHT);
            const XtDataDecoder::DecodedColumn* pPosMain    = findCol(XT_FIELD_FUTURE_POS_MAIN);
            const XtDataDecoder::DecodedColumn* pRealFlag   = findCol("25");  // 0=连续合约, 1=真实合约

            if (!pCode)
                return;

            r_uint32 nRowCount = pCode->rowCount();
            for (r_uint32 i = 0; i < nRowCount; ++i)
            {
                // 提取合约代码 (期货代码不固定6位, 用 %d 而非 %06d)
                string strCode;
                if (pCode->isStringType())
                    strCode = pCode->getString(i);
                else
                {
                    char buf[16];
                    snprintf(buf, sizeof(buf), "%d", pCode->getInt(i));
                    strCode = buf;
                }

                if (strCode.empty())
                    continue;

                // 过滤连续/指数合约: 字段"25"=0 表示非真实合约
                if (pRealFlag && pRealFlag->getInt(i) == 0)
                    continue;

                string strName = (pName && pName->isStringType()) ? pName->getString(i) : "";
                // 服务端期货价格已经是小数, 涨停/跌停是绝对价格
                double dPrevClose  = pLastClose  ? pLastClose->getDouble(i)  : 0;
                double dPrevSettle = pLastSettle ? pLastSettle->getDouble(i) : 0;
                double dLimitUp    = pUpStop     ? pUpStop->getDouble(i)     : 0;
                double dLimitDown  = pDnStop     ? pDnStop->getDouble(i)     : 0;
                r_int32 nPrecisionFut = PRICE_PRECISION_STOCK;

                r_uint64 uKey = tkq::stockHash(strEffMarket, strCode);
                tks::CFutureInstrumentDetailPtr ptrIns = boost::make_shared<tks::CFutureInstrumentDetail>();
                ptrIns->m_stock.m_strExchangeID     = strEffMarket;
                ptrIns->m_stock.m_strInstrumentID   = strCode;
                ptrIns->m_stock.m_strInstrumentName = strName;
                ptrIns->m_dPrevClosePrice           = dPrevClose;
                ptrIns->m_dPrevSettlementPrice      = dPrevSettle;
                ptrIns->m_dLimitUpPrice             = dLimitUp;
                ptrIns->m_dLimitDownPrice           = dLimitDown;
                ptrIns->m_nPrecision                = nPrecisionFut;
                ptrIns->m_stock.m_uSecurityID       = tkq::classify(strEffMarket, strCode);

                // 期货特有字段
                ptrIns->m_strVarietyCode         = (pVariety && pVariety->isStringType())    ? pVariety->getString(i)    : "";
                ptrIns->m_strVarietyName         = (pVarietyNm && pVarietyNm->isStringType()) ? pVarietyNm->getString(i) : "";
                ptrIns->m_nVolumeMultiple       = pVolMult    ? pVolMult->getInt(i)        : 0;
                ptrIns->m_nDeliveryYear         = pDelivYear  ? pDelivYear->getInt(i)      : 0;
                ptrIns->m_nDeliveryMonth        = pDelivMonth ? pDelivMonth->getInt(i)     : 0;
                ptrIns->m_nDeliveryDay          = pDelivDay   ? pDelivDay->getInt(i)       : 0;
                ptrIns->m_strExpireDate         = (pExpireDate && pExpireDate->isStringType())
                                                  ? pExpireDate->getString(i) : "";
                ptrIns->m_dTickSize             = pTickSize   ? pTickSize->getDouble(i)    : 0;
                ptrIns->m_dLongMarginRatio      = pLongMargin ? pLongMargin->getDouble(i)  : 0;
                ptrIns->m_dShortMarginRatio     = pShortMargin? pShortMargin->getDouble(i) : 0;
                ptrIns->m_nMainContract         = pMain       ? pMain->getInt(i)           : 0;
                ptrIns->m_nPositionMainContract = pPosMain    ? pPosMain->getInt(i)        : 0;
                ptrIns->m_bIsRecent             = pRecent     ? (pRecent->getInt(i) != 0)  : false;
                ptrIns->m_bNightFuture          = pNight      ? (pNight->getInt(i) != 0)   : false;
                ptrIns->m_dPreOpenInterest      = pLastOI     ? pLastOI->getDouble(i)      : 0;

                // 补充套利检测: 品种代码含 IPS/SPD/&/空格时也标记为套利
                ptrIns->m_stock.m_uSecurityID = tkq::reclassifySpreadByVariety(
                    ptrIns->m_stock.m_uSecurityID, ptrIns->m_strVarietyCode);

                instruments[uKey] = ptrIns;
            }
        }

        // ── 行式提取: 从 decodeRows 的 JSON 行中提取期货合约 ─────────────
        void fillFutureInstrumentsFromRows(const string& strMarket,
            const json& content,
            unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr>& instruments)
        {
            // 期货期权市场码映射到父级交易所 (IFO→IF, SFO→SF, DFO→DF)
            const char* pEffMarket = optionMarketToParent(strMarket);
            const string& strEffMarket = pEffMarket ? string(pEffMarket) : strMarket;

            if (!content.is_array())
                return;

            std::function<string(const json&, const char*)> getFieldString = [](const json& row, const char* key) -> string {
                if (!row.contains(key)) return "";
                const json& v = row[key];
                if (v.is_string()) return v.as<string>();
                if (v.is_int64() || v.is_uint64()) return std::to_string(v.as<r_int64>());
                return "";
            };
            std::function<double(const json&, const char*)> getFieldDouble = [](const json& row, const char* key) -> double {
                if (!row.contains(key)) return 0;
                const json& v = row[key];
                if (v.is_double()) return v.as<double>();
                if (v.is_int64() || v.is_uint64()) return static_cast<double>(v.as<r_int64>());
                return 0;
            };
            std::function<r_int32(const json&, const char*)> getFieldInt = [](const json& row, const char* key) -> r_int32 {
                if (!row.contains(key)) return 0;
                const json& v = row[key];
                if (v.is_int64() || v.is_uint64()) return static_cast<r_int32>(v.as<r_int64>());
                if (v.is_double()) return static_cast<r_int32>(v.as<double>());
                return 0;
            };

            for (const json& row : content.array_range())
            {
                if (!row.is_object())
                    continue;

                string strCode = getFieldString(row, XT_FIELD_STOCK_CODE);
                if (strCode.empty())
                    continue;

                // [FUT_DUMP] 把服务端原始 JSON 写入文件, 便于排查字段值
                {
                    namespace fs = std::filesystem;
                    static std::unordered_map<std::string, std::ofstream> s_dumps;
                    std::unordered_map<std::string, std::ofstream>::iterator it = s_dumps.find(strMarket);
                    if (it == s_dumps.end())
                        it = s_dumps.emplace(strMarket, std::ofstream("future_raw_" + strMarket + ".txt")).first;
                    if (it->second.is_open())
                    {
                        std::ostringstream oss;
                        row.dump_pretty(oss);
                        it->second << "=== " << strCode << " ===\n" << oss.str() << "\n\n";
                    }
                }

                string strName = getFieldString(row, XT_FIELD_STOCK_NAME);
                double dPrevCloseRaw = getFieldDouble(row, XT_FIELD_STOCK_LAST_CLOSE);
                double dPrevSettleRaw = getFieldDouble(row, XT_FIELD_STOCK_LAST_SETTLE);
                double dLimitUp       = getFieldDouble(row, XT_FIELD_STOCK_UP_STOP);
                double dLimitDown     = getFieldDouble(row, XT_FIELD_STOCK_DN_STOP);

                // 过滤连续/指数合约: 字段"25"=0 表示非真实合约 (IF00/IF01/IF001等)
                if (getFieldInt(row, "25") == 0)
                    continue;

                // 服务端期货价格已经是小数, 不需要除以精度
                // 涨停/跌停字段是绝对价格, 不是变动额
                double dPrevClose  = dPrevCloseRaw;
                double dPrevSettle = dPrevSettleRaw;
                r_int32 nPrecisionFut = PRICE_PRECISION_STOCK;

                r_uint64 uKey = tkq::stockHash(strEffMarket, strCode);
                tks::CFutureInstrumentDetailPtr ptrIns = boost::make_shared<tks::CFutureInstrumentDetail>();
                ptrIns->m_stock.m_strExchangeID     = strEffMarket;
                ptrIns->m_stock.m_strInstrumentID   = strCode;
                ptrIns->m_stock.m_strInstrumentName = strName;
                ptrIns->m_dPrevClosePrice           = dPrevClose;
                ptrIns->m_dPrevSettlementPrice      = dPrevSettle;
                ptrIns->m_dLimitUpPrice             = dLimitUp;
                ptrIns->m_dLimitDownPrice           = dLimitDown;
                ptrIns->m_nPrecision                = nPrecisionFut;
                ptrIns->m_stock.m_uSecurityID       = tkq::classify(strEffMarket, strCode);

                // 期货特有字段
                ptrIns->m_strVarietyCode         = getFieldString(row, XT_FIELD_FUTURE_VARIETY);
                ptrIns->m_strVarietyName         = getFieldString(row, XT_FIELD_FUTURE_VARIETY_NAME);
                ptrIns->m_nVolumeMultiple       = getFieldInt   (row, XT_FIELD_FUTURE_VOL_MULT);
                ptrIns->m_nDeliveryYear         = getFieldInt   (row, XT_FIELD_FUTURE_DELIV_YEAR);
                ptrIns->m_nDeliveryMonth        = getFieldInt   (row, XT_FIELD_FUTURE_DELIV_MONTH);
                ptrIns->m_nDeliveryDay          = getFieldInt   (row, XT_FIELD_FUTURE_DELIV_DAY);
                ptrIns->m_strExpireDate         = getFieldString(row, XT_FIELD_FUTURE_EXPIRE_DATE);
                ptrIns->m_dTickSize             = getFieldDouble(row, XT_FIELD_FUTURE_TICK_SIZE);
                ptrIns->m_dLongMarginRatio      = getFieldDouble(row, XT_FIELD_FUTURE_LONG_MARGIN);
                ptrIns->m_dShortMarginRatio     = getFieldDouble(row, XT_FIELD_FUTURE_SHORT_MARGIN);
                ptrIns->m_nMainContract         = getFieldInt   (row, XT_FIELD_FUTURE_MAIN);
                ptrIns->m_nPositionMainContract = getFieldInt   (row, XT_FIELD_FUTURE_POS_MAIN);
                ptrIns->m_bIsRecent             = getFieldInt   (row, XT_FIELD_FUTURE_RECENT)    != 0;
                ptrIns->m_bNightFuture          = getFieldInt   (row, XT_FIELD_FUTURE_NIGHT)     != 0;
                ptrIns->m_dPreOpenInterest      = getFieldDouble(row, XT_FIELD_STOCK_LAST_OPEN_INT);

                // 补充套利检测: 品种代码含 IPS/SPD/&/空格时也标记为套利
                ptrIns->m_stock.m_uSecurityID = tkq::reclassifySpreadByVariety(
                    ptrIns->m_stock.m_uSecurityID, ptrIns->m_strVarietyCode);

                instruments[uKey] = ptrIns;
            }
        }

        // ── 快速路径: 期货合约列表多分片请求 + 行式解码 ───────────────
        bool requestFutureListFast(const char* strLabel, const char* strFunc,
            const json& params, const string& strMarket,
            unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr>& instruments)
        {
            using clock = std::chrono::steady_clock;

            clock::time_point t0 = clock::now();
            std::vector<json> resp = m_session->requestAll(strFunc, params);
            clock::time_point t1 = clock::now();
            if (resp.empty())
            {
                LOGI("[DATA] {}: net={}ms shards=0 (empty)",
                     strLabel,
                     std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count());
                return false;
            }

            r_uint32 nTotalRows = 0;
            clock::time_point tDecode = clock::now();
            for (const json& shard : resp)
            {
                if (shard.empty())
                    continue;

                // requestByDaily 返回行式 BSON, 用 decodeRows 解码
                json decoded = XtDataDecoder::decodeRows(shard);
                if (decoded.empty() || !decoded.contains(XT_RSP_CONTENT))
                    continue;

                const json& content = decoded[XT_RSP_CONTENT];
                if (!content.is_array())
                    continue;

                nTotalRows += static_cast<r_uint32>(content.size());
                fillFutureInstrumentsFromRows(strMarket, content, instruments);
            }
            clock::time_point t2 = clock::now();

            LOGI("[DATA] {}: net={}ms decode={}ms shards={} rows={}",
                 strLabel,
                 std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count(),
                 std::chrono::duration_cast<std::chrono::milliseconds>(t2 - tDecode).count(),
                 resp.size(), nTotalRows);

            return nTotalRows > 0;
        }

        // ── 快速路径: 从列数据直接填 CETFDetail (ETF 申赎清单) ──────────
        void fillETFDetailsFromColumns(const string& strMarket,
            const std::unordered_map<std::string, XtDataDecoder::DecodedColumn>& columns,
            unordered_map<r_uint64, tks::CETFDetailPtr>& etfList)
        {
            std::function<const XtDataDecoder::DecodedColumn*(const char*)> findCol = [&](const char* fieldName) -> const XtDataDecoder::DecodedColumn* {
                std::unordered_map<std::string, XtDataDecoder::DecodedColumn>::const_iterator it = columns.find(fieldName);
                return (it != columns.end()) ? &it->second : nullptr;
            };

            const XtDataDecoder::DecodedColumn* pCode    = findCol(XT_FIELD_ETF_CR_CODE);
            const XtDataDecoder::DecodedColumn* pName    = findCol(XT_FIELD_ETF_CR_NAME);
            const XtDataDecoder::DecodedColumn* pCash    = findCol(XT_FIELD_ETF_CR_CASH_COMPONENT);
            const XtDataDecoder::DecodedColumn* pNavPer  = findCol(XT_FIELD_ETF_CR_NAV_PER_CU);
            const XtDataDecoder::DecodedColumn* pNav     = findCol(XT_FIELD_ETF_CR_NAV);
            const XtDataDecoder::DecodedColumn* pEcc     = findCol(XT_FIELD_ETF_CR_ECC);
            const XtDataDecoder::DecodedColumn* pMaxCash = findCol(XT_FIELD_ETF_CR_MAX_CASH_RATIO);
            const XtDataDecoder::DecodedColumn* pPublish = findCol(XT_FIELD_ETF_CR_PUBLISH);
            const XtDataDecoder::DecodedColumn* pCU      = findCol(XT_FIELD_ETF_CR_CU);
            const XtDataDecoder::DecodedColumn* pCanCre  = findCol(XT_FIELD_ETF_CR_CAN_CREATION);
            const XtDataDecoder::DecodedColumn* pCanRed  = findCol(XT_FIELD_ETF_CR_CAN_REDEMPTION);
            const XtDataDecoder::DecodedColumn* pCreLim  = findCol(XT_FIELD_ETF_CR_CREATION_LIMIT);
            const XtDataDecoder::DecodedColumn* pRedLim  = findCol(XT_FIELD_ETF_CR_REDEMPTION_LIMIT);

            if (!pCode)
                return;

            r_uint32 nRowCount = pCode->rowCount();

            for (r_uint32 i = 0; i < nRowCount; ++i)
            {
                string strCode;
                if (pCode->isStringType())
                    strCode = pCode->getString(i);
                else
                {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "%06d", pCode->getInt(i));
                    strCode = buf;
                }

                if (strCode.empty())
                    continue;

                tks::CETFDetailPtr ptrETF = boost::make_shared<tks::CETFDetail>();
                ptrETF->m_etfExchID        = strMarket;
                ptrETF->m_etfCode          = strCode;
                ptrETF->m_etfName          = (pName && pName->isStringType()) ? pName->getString(i) : "";
                ptrETF->m_cashBalance      = pCash    ? pCash->getDouble(i)    : 0;
                ptrETF->m_navPerCU         = pNavPer  ? pNavPer->getDouble(i)  : 0;
                ptrETF->m_nav              = pNav     ? pNav->getDouble(i)     : 0;
                ptrETF->m_ecc              = pEcc     ? pEcc->getDouble(i)     : 0;
                ptrETF->m_maxCashRatio     = pMaxCash ? pMaxCash->getDouble(i) : 0;
                ptrETF->m_needPublish      = pPublish ? pPublish->getInt(i)    : 0;
                ptrETF->m_reportUnit       = pCU      ? pCU->getInt(i)         : 0;
                ptrETF->m_enableCreation   = pCanCre  ? pCanCre->getInt(i)     : 0;
                ptrETF->m_enableRedemption = pCanRed  ? pCanRed->getInt(i)     : 0;
                ptrETF->m_creationLimit    = pCreLim  ? pCreLim->getInt(i)     : 0;
                ptrETF->m_redemptionLimit  = pRedLim  ? pRedLim->getInt(i)     : 0;

                r_uint64 uKey = tkq::stockHash(strMarket, strCode);
                etfList[uKey] = ptrETF;
            }
        }

        // ── Update price cache ────────────────────────────────────────
        void updatePriceCache(const string& strMarket, const string& strCode,
                              double dLastPrice, double dHigh, double dLow,
                              double dOpen, double dPreClose)
        {
            r_uint64 uKey = tkq::stockHash(strMarket, strCode);

            tks::CStockInstrumentPricePtr ptrPrice = tku::getMapValue(
                m_priceCache, uKey, tks::CStockInstrumentPricePtr());
            if (!ptrPrice)
            {
                ptrPrice = boost::make_shared<tks::CStockInstrumentPrice>();
                ptrPrice->m_stock.m_strExchangeID   = strMarket;
                ptrPrice->m_stock.m_strInstrumentID = strCode;
                m_priceCache[uKey] = ptrPrice;
            }

            ptrPrice->m_dLastPrice    = dLastPrice;
            ptrPrice->m_dHighestPrice = dHigh;
            ptrPrice->m_dLowestPrice  = dLow;
            ptrPrice->m_dOpenPrice    = dOpen;
            if (dPreClose > 0)
            {
                ptrPrice->m_dUpDown     = dLastPrice - dPreClose;
                ptrPrice->m_dUpDownRate = (ptrPrice->m_dUpDown / dPreClose) * 100.0;
            }
        }

        // ── Handle quote subscription response ────────────────────────
        void handleQuotePush(const string& strMarket, const json& resp)
        {
            if (!resp.contains(XT_RSP_PARAMS))
                return;

            const json& params = resp[XT_RSP_PARAMS];

            // ── B/T 格式: 镜像全推 (压缩二进制 + 压缩类型) ──
            if (params.contains("B") && params["B"].is_byte_string())
            {
                // 获取或创建该市场的 decoder, 并解码
                // H2: 缩小锁范围 — ReadLock 查找, WriteLock 仅插入, decode 在 decoder 互斥锁下执行
                std::unordered_map<r_uint64, tks::CStockInstrumentPricePtr> decoded;
                boost::shared_ptr<CMirrorDecoder> pDecoder;
                {
                    tku::ReadLock lk(m_decoderMutex);
                    std::unordered_map<string, boost::shared_ptr<CMirrorDecoder> >::iterator dit = m_mirrorDecoders.find(strMarket);
                    if (dit != m_mirrorDecoders.end())
                        pDecoder = dit->second;
                }
                if (!pDecoder)
                {
                    tku::WriteLock lk(m_decoderMutex);
                    pDecoder = m_mirrorDecoders[strMarket];
                    if (!pDecoder)
                    {
                        pDecoder = boost::make_shared<CMirrorDecoder>();
                        m_mirrorDecoders[strMarket] = pDecoder;
                    }
                }
                {
                    std::lock_guard<std::mutex> dlk(pDecoder->m_decodeMutex);
                    decoded = pDecoder->decode(strMarket, params);
                }
                if (decoded.empty())
                {
                    return;
                }

                // 收集变更 (镜像路径: 不写 m_priceCache, CQuotePriceCenter 已存储)
                // m_priceCache 仅 Z/C 格式路径需要维护状态
                unordered_map<r_uint64, tks::CStockInstrumentPricePtr> changedPrices;
                changedPrices = std::move(decoded);

                // 分发到 CQuotePriceCenter
                if (!changedPrices.empty())
                {
                    tkd::CQuotePriceCenter::instance()->updatePrices(changedPrices);
                }
                return;
            }

            // ── Z/C 格式: 行式数据 (非镜像推送) ──
            json decodedContent;
            const json* pContent = nullptr;
            if (params.contains(XT_RSP_ZLIB))
            {
                json decoded = XtDataDecoder::decode(params);
                if (decoded.empty() || !decoded.contains(XT_RSP_CONTENT))
                    return;
                decodedContent = std::move(decoded[XT_RSP_CONTENT]);
                pContent = &decodedContent;
            }
            else
            {
                if (params.contains(XT_RSP_HISTORY))
                {
                    r_int32 hisFlag = params[XT_RSP_HISTORY].as<r_int32>();
                    if (hisFlag != XT_HIS_FLAG_PUSH)
                        return;
                }
                if (params.contains(XT_RSP_CONTENT) && params[XT_RSP_CONTENT].is_array())
                    pContent = &params[XT_RSP_CONTENT];
            }

            if (pContent && pContent->is_array())
            {
                const json& content = *pContent;
                unordered_map<r_uint64, tks::CStockInstrumentPricePtr> changedPrices;
                {
                    tku::WriteLock lk(m_priceMutex);
                    for (std::size_t i = 0; i < content.size(); ++i)
                    {
                        const json& elem = content[i];
                        if (!elem.is_object())
                            continue;
                        string strCode;
                        double dPrice = 0, dHigh = 0, dLow = 0, dOpen = 0, dPreClose = 0;
                        for (const json::key_value_type& m : elem.object_range())
                        {
                            r_int32 fid = atoi(m.key().c_str());
                            switch (fid)
                            {
                            case XT_L1_FIELD_CODE:
                                if (m.value().is_int64())
                                {
                                    r_int32 code = m.value().as<r_int32>();
                                    char buf[8];
                                    snprintf(buf, sizeof(buf), "%06d", code);
                                    strCode = buf;
                                }
                                else if (m.value().is_string())
                                    strCode = m.value().as<std::string>();
                                break;
                            case XT_L1_FIELD_LAST_PRICE: dPrice    = m.value().as<double>(); break;
                            case XT_L1_FIELD_HIGH:       dHigh     = m.value().as<double>(); break;
                            case XT_L1_FIELD_LOW:        dLow      = m.value().as<double>(); break;
                            case XT_L1_FIELD_OPEN:       dOpen     = m.value().as<double>(); break;
                            case XT_L1_FIELD_PRE_CLOSE:  dPreClose = m.value().as<double>(); break;
                            default: break;
                            }
                        }
                        if (!strCode.empty())
                        {
                            updatePriceCache(strMarket, strCode,
                                dPrice, dHigh, dLow, dOpen, dPreClose);
                            r_uint64 uKey = tkq::stockHash(strMarket, strCode);
                            changedPrices[uKey] = m_priceCache[uKey];
                        }
                    }
                }
                if (!changedPrices.empty())
                {
                    tkd::CQuotePriceCenter::instance()->updatePrices(changedPrices);
                }
            }
        }

        // ── 期货全推行情处理 (独立于股票, 使用 CFutureMirrorDecoder) ──────
        void handleFutureQuotePush(const string& strMarket, const json& resp)
        {
            if (!resp.contains(XT_RSP_PARAMS))
                return;

            const json& params = resp[XT_RSP_PARAMS];

            // ── B/T 格式: 镜像全推 (压缩二进制 + 压缩类型) ──
            if (params.contains("B") && params["B"].is_byte_string())
            {
                // 获取或创建该市场的期货 decoder, 并解码
                // H2: 缩小锁范围 — ReadLock 查找, WriteLock 仅插入, decode 在 decoder 互斥锁下执行
                std::unordered_map<r_uint64, tks::CFutureInstrumentPricePtr> decoded;
                boost::shared_ptr<CFutureMirrorDecoder> pDecoder;
                {
                    tku::ReadLock lk(impl->m_futureDecoderMutex);
                    std::unordered_map<string, boost::shared_ptr<CFutureMirrorDecoder> >::iterator dit = impl->m_futureMirrorDecoders.find(strMarket);
                    if (dit != impl->m_futureMirrorDecoders.end())
                        pDecoder = dit->second;
                }
                if (!pDecoder)
                {
                    tku::WriteLock lk(impl->m_futureDecoderMutex);
                    pDecoder = impl->m_futureMirrorDecoders[strMarket];
                    if (!pDecoder)
                    {
                        pDecoder = boost::make_shared<CFutureMirrorDecoder>();
                        impl->m_futureMirrorDecoders[strMarket] = pDecoder;
                    }
                }
                {
                    std::lock_guard<std::mutex> dlk(pDecoder->m_decodeMutex);
                    decoded = pDecoder->decode(strMarket, params);
                }
                if (decoded.empty())
                {
                    return;
                }

                // 期货期权市场码映射到父级交易所 (IFO→IF, SFO→SF, DFO→DF)
                // 使价格 key 与合约 key 一致 (合约加载时已做同样映射)
                const char* pEffMarket = optionMarketToParent(strMarket);
                if (pEffMarket)
                {
                    string strEff(pEffMarket);
                    std::unordered_map<r_uint64, tks::CFutureInstrumentPricePtr> remapped;
                    remapped.reserve(decoded.size());
                    for (std::pair<const r_uint64, tks::CFutureInstrumentPricePtr>& pair : decoded)
                    {
                        if (!pair.second) continue;
                        pair.second->m_stock.m_strExchangeID = strEff;
                        r_uint64 uNewKey = tkq::stockHash(strEff, pair.second->m_stock.m_strInstrumentID);
                        remapped[uNewKey] = pair.second;
                    }
                    decoded = std::move(remapped);
                }

                // 收集变更 (m_futurePriceCache 已删除 — CQuotePriceCenter 已存储, 无需本地缓存)
                vector<tks::CFutureInstrumentPricePtr> changedPrices;
                for (const std::pair<const r_uint64, tks::CFutureInstrumentPricePtr>& pair : decoded)
                    changedPrices.push_back(pair.second);

                // 更新 DataCenter 期货价格存储 + 发射信号
                if (!changedPrices.empty())
                {
                    tkd::CQuotePriceCenter::instance()->updateFuturePrices(decoded);
                    impl->m_sigFuturePriceChanged(changedPrices);
                }
                return;
            }
        }

        // ── K线推送处理 ────────────────────────────────────────────────
        // 订阅回调: resp 包含 "params", params 内有 "Z"(压缩) 或 "C"(非压缩)
        // nPeriod: XT_PERIOD_ONE_DAY=日线, XT_PERIOD_ONE_MINUTE=分时
        void handleKLinePush(const string& strMarket, const string& strCode,
                             r_int64 nPeriod, const json& resp)
        {
            const json* pParams = nullptr;
            if (resp.contains(XT_RSP_PARAMS))
                pParams = &resp[XT_RSP_PARAMS];
            else if (resp.is_object() && (resp.contains(XT_RSP_ZLIB) || resp.contains(XT_RSP_CONTENT)))
                pParams = &resp;
            if (!pParams) {
                LOGW("[PUSH] handleKLinePush: no params in resp, market={} code={} period={}", strMarket, strCode, nPeriod);
                return;
            }

            const json& params = *pParams;

            // HIS 标记: 0=推送, 1=分段, 2=完成
            r_int32 hisFlag = -1;
            if (params.contains(XT_RSP_HISTORY))
                hisFlag = params[XT_RSP_HISTORY].as<r_int32>();

            // 从 params 提取实际的 market/stock
            string strActualMarket = strMarket;
            string strActualCode   = strCode;
            if (params.contains(XT_REQ_MARKET) && params[XT_REQ_MARKET].is_string())
                strActualMarket = params[XT_REQ_MARKET].as<string>();
            if (params.contains(XT_REQ_STOCK))
            {
                const json& sv = params[XT_REQ_STOCK];
                if (sv.is_string())
                    strActualCode = sv.as<string>();
                else if (sv.is_int64())
                {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "%06d", sv.as<r_int32>());
                    strActualCode = buf;
                }
            }

            // 处理推送(0)和分段历史(1); 完成标记(2)通常无数据, 跳过
            if (hisFlag == XT_HIS_FLAG_COMPLETE)
                return;

            // 解码 K线 (decodeKLine 支持 "Z" zlib 和 "B" 非zlib)
            if (!params.contains("Z") && !params.contains("B"))
                return;

            std::vector<XtDataDecoder::KLineRow> rows = XtDataDecoder::decodeKLine(params);
            if (rows.empty()) {
                // 推送数据为空 (非交易时段或无新K线), 正常行为, 不打印
                return;
            }

            if (nPeriod == XT_PERIOD_ONE_DAY)
                handleDailyKLineData(strActualMarket, strActualCode, rows);
            else
                handleTimeShareKLineData(strActualMarket, strActualCode, rows);
        }

        // ── 日线数据处理: KLineRow → CDailyKLine, 增量合并到 DataCenter ──
        void handleDailyKLineData(const string& strMarket, const string& strCode,
                                  const std::vector<XtDataDecoder::KLineRow>& rows)
        {
            if (strCode.empty() || strCode == XT_STOCK_ALL) {
                LOGI("[PUSH] handleDailyKLineData: skip {} (code={} rows={})", strMarket, strCode, rows.size());
                return;
            }

            r_uint64 uKey = tkq::stockHash(strMarket, strCode);
            map<r_int32, tks::CDailyKLinePtr> klineMap;

            for (const XtDataDecoder::KLineRow& row : rows)
            {
                r_int32 tradeDate = msToDate(row.time);
                if (tradeDate <= 0) continue;

                tks::CDailyKLinePtr ptrK = boost::make_shared<tks::CDailyKLine>();
                ptrK->m_dOpen    = row.open;
                ptrK->m_dColse   = row.close;
                ptrK->m_dLowest  = row.low;
                ptrK->m_dHighest = row.high;
                ptrK->m_dVolume  = static_cast<double>(row.volume);
                ptrK->m_dAmount  = row.amount;
                klineMap[tradeDate] = ptrK;
            }

            if (!klineMap.empty())
            {
                unordered_map<r_uint64, map<r_int32, tks::CDailyKLinePtr> > updateMap;
                updateMap[uKey] = std::move(klineMap);
                tkd::CInstrumentCenter::instance()->updateDailyKLines(updateMap);
            }
        }

        // ── 分时数据处理: KLineRow → CTimeShareKLine, 写入 DataCenter + 发射信号 ──
        void handleTimeShareKLineData(const string& strMarket, const string& strCode,
                                      const std::vector<XtDataDecoder::KLineRow>& rows)
        {
            if (strCode.empty()) return;

            // 只保留今天交易日的数据 (服务器会推历史1分钟线, 不应混入分时图)
            bool bFuture = isFutureMarket(strMarket);
            r_int32 nTodayDate = bFuture
                ? (r_int32)tkd::CInstrumentCenter::instance()->getMaxFutureTradeDate()
                : tkd::CInstrumentCenter::instance()->getMaxStockTradeDate();

            // 期货夜盘可能跨午夜, 用时间戳范围过滤 [前一天21:00, 今天16:00]
            r_int64 nRangeStart = 0;
            r_int64 nRangeEnd = 0;
            if (bFuture)
            {
                r_int64 nTodayMs = dateToMs(nTodayDate);
                nRangeStart = nTodayMs - 3 * 3600 * 1000;  // 前一天 21:00
                nRangeEnd   = nTodayMs + 16 * 3600 * 1000;  // 今天 16:00
            }

            r_uint64 uKey = tkq::stockHash(strMarket, strCode);
            vector<tks::CTimeShareKLinePtr> klines;
            klines.reserve(rows.size());

            for (const XtDataDecoder::KLineRow& row : rows)
            {
                // 过滤非今天的数据
                if (bFuture)
                {
                    if (row.time < nRangeStart || row.time > nRangeEnd)
                        continue;
                }
                else
                {
                    r_int32 rowDate = msToDate(row.time);
                    if (rowDate != nTodayDate)
                        continue;
                }

                tks::CTimeShareKLinePtr ptrK = boost::make_shared<tks::CTimeShareKLine>();
                ptrK->m_nTime     = row.time;
                ptrK->m_dOpen     = row.open;
                ptrK->m_dHigh     = row.high;
                ptrK->m_dLow      = row.low;
                ptrK->m_dClose    = row.close;
                ptrK->m_dPreClose = row.preClose;
                ptrK->m_dVolume   = static_cast<double>(row.volume);
                ptrK->m_dAmount   = row.amount;
                klines.push_back(ptrK);
            }

            if (!klines.empty())
            {
                tkd::CInstrumentCenter::instance()->updateTimeShareKLine(uKey, klines);
                m_sigTimeShareKLine(strMarket, strCode, klines);
            }
        }
    };

    /************************************************************************/
    /* class CXtQuoteClient                                                */
    /************************************************************************/
    CXtQuoteClient::CXtQuoteClient(XunTouQuoteMode eMode)
    {
        impl = boost::make_shared<CXtQuoteClientPrivate>(this);
        impl->m_eMode = eMode;
    }

    CXtQuoteClient::~CXtQuoteClient()
    {
        disconnect();
    }

    void CXtQuoteClient::setConfig(const XtQuoteClientConfig& config)
    {
        impl->m_config = config;
    }

    bool CXtQuoteClient::connect()
    {
        if (impl->m_bConnected)
            return true;

        // Create session and connect (NetFactory init + TcpSession + XtProtocolHandler all inside)
        impl->m_session = std::make_unique<tkn::xt::XtRpcSession>();

        CXtQuoteClientPrivate* pImpl = impl.get();
        impl->m_session->setConnectedHandler(
            [pImpl]() {
                pImpl->m_bConnected = true;
                // 不重置 m_tLastDisconnectLog: 60秒节流窗口跨多次连接保持有效
                pImpl->m_sigConnected();
                // 集中行情模式: 连接建立后异步登录
                // (不能在 IO 线程同步 bsonRequest, 会死锁; 也不能在 connect() 里同步调,
                //  因为 connect() 返回时连接尚未建立, m_bConnected 还是 false)
                if (pImpl->m_eMode == XTQM_CENTRALIZED)
                {
                    tku::CExecutorHub::instance()->submit(tku::POOL_QUOTE, [pImpl]() {
                        if (pImpl->doLogin())
                        {
                            LOGI("[CONN] login success, mode={}",
                                 static_cast<r_int32>(pImpl->m_eMode));
                            pImpl->m_sigLogined();
                            // 登录成功后重新订阅 (断线重连场景)
                            pImpl->impl->resubscribeAll();
                        }
                        else
                        {
                            LOGW("[CONN] login failed");
                        }
                    });
                }
                else
                {
                    // 普通行情: 连接建立后直接重新订阅
                    // (断线重连场景; 首次连接时订阅集合为空, no-op)
                    pImpl->impl->resubscribeAll();
                }
            });
        impl->m_session->setDisconnectedHandler(
            [pImpl](std::error_code ec) {
                // 去重/状态翻转/发信号统一在 onConnectionLost 内完成
                // (error 可能先于 close 到达, 旧逻辑在此提前 return 会吞掉 sigDisconnected)
                pImpl->onConnectionLost(ec);
            });
        impl->m_session->setErrorHandler(
            [pImpl](std::error_code ec) {
                LOGE("[CONN] connection error: mode={}, ec={}/{}",
                     pImpl->m_eMode == XTQM_CENTRALIZED ? "centralized" : "normal",
                     ec.value(), ec.category().name());
                // 先报错后关连接(如超时): 在这里完成断线翻转并通知一次, 随后的 close 回调自动去重
                pImpl->onConnectionLost(ec);
            });

        // 安装 dispatcher 接收服务器主动通知 (未匹配帧, 如 trade_date_changed)
        impl->m_tradeDateDispatcher = std::make_shared<TradeDateDispatcher>();
        impl->m_tradeDateDispatcher->onUnmatched =
            [](const tkn::DecodedMessage& msg) {
                // 服务器通知是简单 JSON 串: {"type":"trade_date_changed","date":20261121,...}
                // 用轻量字符串解析, 避免 jsoncons/bson 重头导致编译器堆溢出
                std::string str(reinterpret_cast<const char*>(msg.payload.data()),
                                msg.payload.size());
                if (str.find("\"trade_date_changed\"") == std::string::npos)
                    return;
                // 定位 "date": 后的整数
                std::size_t pos = str.find("\"date\"");
                if (pos == std::string::npos)
                    return;
                pos = str.find(':', pos);
                if (pos == std::string::npos)
                    return;
                ++pos;
                while (pos < str.size() && (str[pos] == ' ' || str[pos] == '\t')) ++pos;
                r_int64 nDate = 0;
                bool bNeg = (pos < str.size() && str[pos] == '-');
                if (bNeg) ++pos;
                bool bValid = false;
                while (pos < str.size() && str[pos] >= '0' && str[pos] <= '9')
                {
                    nDate = nDate * 10 + (str[pos] - '0');
                    ++pos;
                    bValid = true;
                }
                if (bNeg) nDate = -nDate;
                if (bValid)
                {
                    // 区分股票/期货交易日变更:
                    // 夜盘时段 (18:00~09:00) 只有期货交易, 日期变更为期货;
                    // 日盘时段 (09:00~18:00) 股票开盘, 日期变更为股票
                    r_int32 nHour = QDateTime::currentDateTime().time().hour();
                    if (nHour >= 18 || nHour < 9)
                    {
                        LOGI("[PUSH] trade_date_changed {} → future (night session)", nDate);
                        tkd::CInstrumentCenter::instance()->notifyFutureTradeDateChanged(nDate);
                    }
                    else
                    {
                        LOGI("[PUSH] trade_date_changed {} → stock (day session)", nDate);
                        tkd::CInstrumentCenter::instance()->notifyStockTradeDateChanged(nDate);
                    }
                }
            };
        impl->m_session->setDispatcher(impl->m_tradeDateDispatcher);

        std::string_view strHost(impl->m_config.strHost);
        r_uint16 nPort = static_cast<r_uint16>(impl->m_config.nPort);

        LOGI("[CONN] connect: mode={} host={} port={} user={}",
             impl->m_eMode == XTQM_CENTRALIZED ? "centralized" : "normal",
             impl->m_config.strHost, nPort, impl->m_config.strUser);

        if (!impl->m_session->connect(strHost, nPort))
        {
            LOGE("[CONN] connect: session->connect failed for {}:{}",
                 impl->m_config.strHost, nPort);
            return false;
        }

        // 集中行情登录已在 connectedHandler 里异步执行 (连接建立后 doLogin)
        return true;
    }

    void CXtQuoteClient::disconnect()
    {
        if (!impl->m_bConnected)
            return;

        // Unsubscribe L1 quotes
        set<string> markets, tsKeys, dailyKeys;
        {
            std::lock_guard<std::mutex> lk(impl->m_subMutex);
            markets = impl->m_subscribedMarkets;
            tsKeys = impl->m_subscribedTimeShare;
            dailyKeys = impl->m_subscribedDaily;
            impl->m_subscribedAllDaily.clear();
        }
        for (const string& strMkt : markets)
        {
            unsubscribeMirrorQuoter(strMkt);
        }

        // Unsubscribe time-share K-line
        for (const string& strKey : tsKeys)
        {
            size_t nPos = strKey.find(':');
            if (nPos != string::npos)
                unsubscribeTimeShareKLine(strKey.substr(0, nPos), strKey.substr(nPos + 1));
        }

        // Unsubscribe daily K-line
        for (const string& strKey : dailyKeys)
        {
            size_t nPos = strKey.find(':');
            if (nPos != string::npos)
                unsubscribeDailyKLine(strKey.substr(0, nPos), strKey.substr(nPos + 1));
        }
        {
            std::lock_guard<std::mutex> lk(impl->m_subMutex);
            impl->m_subscribedMarkets.clear();
            impl->m_subscribedTimeShare.clear();
            impl->m_subscribedDaily.clear();
        }

        // Close session (cancels pending requests, closes TcpSession)
        impl->m_session.reset();

        impl->m_bConnected = false;
        impl->m_bLogined = false;
    }

    bool CXtQuoteClient::isConnected() const
    {
        return impl->m_bConnected;
    }

    boost::signals2::connection CXtQuoteClient::connectOnConnected(std::function<void()> slot)
    {
        boost::signals2::connection conn = impl->m_sigConnected.connect(slot);
        // 若已连接, 立即触发 (信号可能在 connect() 时已发射, 此时无监听者)
        if (impl->m_bConnected)
            slot();
        return conn;
    }

    boost::signals2::connection CXtQuoteClient::connectOnLogined(std::function<void()> slot)
    {
        boost::signals2::connection conn = impl->m_sigLogined.connect(slot);
        // 若已登录, 立即触发
        if (impl->m_bLogined)
            slot();
        return conn;
    }

    boost::signals2::connection CXtQuoteClient::connectOnDisconnected(std::function<void()> slot)
    {
        return impl->m_sigDisconnected.connect(slot);
    }

    void CXtQuoteClient::resubscribeAll()
    {
        if (!impl->m_bConnected)
            return;

        // 重新订阅全推行情 (服务器侧状态已丢失, 需重新发送订阅请求)
        set<string> markets, tsKeys, futureMarkets, dailyKeys;
        {
            std::lock_guard<std::mutex> lk(impl->m_subMutex);
            markets = impl->m_subscribedMarkets;
            impl->m_subscribedMarkets.clear();
            tsKeys = impl->m_subscribedTimeShare;
            impl->m_subscribedTimeShare.clear();
            futureMarkets = m_subscribedFutureMarkets;
            m_subscribedFutureMarkets.clear();
            dailyKeys = impl->m_subscribedDaily;
            impl->m_subscribedDaily.clear();
        }
        for (const string& strMkt : markets)
        {
            LOGI("[SUB] resubscribe mirror market={}", strMkt);
            subscribeMirrorQuoter(strMkt);
        }

        // 重新订阅分时K线 (持续推送, 断线后需重订阅; 切换合约时有退订, 集合中仅当前合约)
        for (const string& strKey : tsKeys)
        {
            size_t nPos = strKey.find(':');
            if (nPos != string::npos)
            {
                LOGI("[SUB] resubscribe timeshare {}", strKey);
                subscribeTimeShareKLine(strKey.substr(0, nPos), strKey.substr(nPos + 1));
            }
        }

        // 重新订阅期货全推行情 (独立于股票, 断线后需重订阅)
        for (const string& strMkt : futureMarkets)
        {
            LOGI("[SUB] resubscribe future market={}", strMkt);
            subscribeFutureQuoter(strMkt);
        }

        // 重新订阅日线K线 (断线后需重订阅)
        for (const string& strKey : dailyKeys)
        {
            size_t nPos = strKey.find(':');
            if (nPos != string::npos)
            {
                LOGI("[SUB] resubscribe daily {}", strKey);
                subscribeDailyKLine(strKey.substr(0, nPos), strKey.substr(nPos + 1));
            }
        }
    }

    void CXtQuoteClient::resubscribeTimeShare()
    {
        if (impl->m_eMode != XTQM_CENTRALIZED || !impl->m_bLogined)
            return;

        // 重新订阅分时K线 (使用新交易日作为 startTime)
        set<string> tsKeys;
        {
            std::lock_guard<std::mutex> lk(impl->m_subMutex);
            tsKeys = impl->m_subscribedTimeShare;
            impl->m_subscribedTimeShare.clear();
        }
        for (const string& strKey : tsKeys)
        {
            size_t nPos = strKey.find(':');
            if (nPos != string::npos)
            {
                LOGI("[SUB] resubscribe timeshare (trade date changed) {}", strKey);
                subscribeTimeShareKLine(strKey.substr(0, nPos), strKey.substr(nPos + 1));
            }
        }
    }

    XunTouQuoteMode CXtQuoteClient::mode() const
    {
        return impl->m_eMode;
    }

    bool CXtQuoteClient::login()
    {
        return impl->doLogin();
    }

    bool CXtQuoteClient::isLogined() const
    {
        return impl->m_bLogined;
    }

    bool CXtQuoteClient::requestTradeDates(const string& strMarket)
    {
        if (!impl->m_bConnected)
            return false;

        json params;
        params[XT_REQ_MARKET]     = strMarket;
        params[XT_REQ_STOCK]      = XT_STOCK_SPECIAL;
        params[XT_REQ_META_ID]    = META_ID_TRADE_DATE;
        params[XT_REQ_PERIOD]     = XT_PERIOD_ONE_DAY;
        params[XT_REQ_START_TIME] = XT_TIMETAG_START;
        params[XT_REQ_TIMETAG]    = XT_TIMETAG_LATEST;
        params[XT_REQ_COMPRESS]   = true;
        params["traderDate"] = 2;

        // 多分片请求 + 解码合并 (带耗时日志)
        json merged = impl->requestAllAndDecode("requestTradeDates", "requestByCount", params);
        if (merged.empty())
            return false;

        set<r_int64> tradeDates;
        if (!impl->parseTradeDates(merged, tradeDates))
            return false;

        // 按市场类型分别设置交易日, 避免期货交易日污染股票交易日
        if (isFutureMarket(strMarket))
            tkd::CInstrumentCenter::instance()->setFutureTradeDates(tradeDates);
        else
            tkd::CInstrumentCenter::instance()->setStockTradeDates(tradeDates);
        return true;
    }

    bool CXtQuoteClient::requestStockList(const string& strMarket, r_int64 nDate)
    {
        if (!impl->m_bConnected)
            return false;

        json params;
        params["stockList"]  = true;
        params[XT_REQ_MARKET]     = strMarket;
        params[XT_REQ_META_ID]    = META_ID_STOCK_LIST;
        params[XT_REQ_STOCK]      = XT_STOCK_ALL;
        params[XT_REQ_PERIOD]     = XT_PERIOD_ONE_DAY;
        params[XT_REQ_TIMETAG]    = dateToMs(nDate);
        params[XT_REQ_COMPRESS]   = true;

        // Merge with existing instruments (avoid SH/SZ overwrite)
        unordered_map<r_uint64, tks::CStockInstrumentDetailPtr> instruments;
        boost::shared_ptr<const unordered_map<r_uint64, tks::CStockInstrumentDetailPtr> > ptrExisting =
            tkd::CInstrumentCenter::instance()->getInstruments();
        if (ptrExisting)
            instruments = *ptrExisting;

        // 快速路径: 列式解码, 跳过 JSON 行式中转 (pass2 col2row ~15s → ~0s)
        std::string strLabel = "requestStockList_" + strMarket;
        if (!impl->requestStockListFast(strLabel.c_str(), "requestByDaily",
                                         params, strMarket, instruments))
            return false;

        tkd::CInstrumentCenter::instance()->setInstruments(instruments);
        return true;
    }

    bool CXtQuoteClient::subscribeMirrorQuoter(const string& strMarket)
    {
        if (!impl->m_bConnected)
            return false;

        {
            std::lock_guard<std::mutex> lk(impl->m_subMutex);
            if (!impl->m_subscribedMarkets.insert(strMarket).second)
                return true;
        }

        // 构造 subscribeQuotesMirror 订阅参数 (对齐 demo CPyQuoteClient::subscribeMirrorQuoter)
        json params;
        params[XT_REQ_MARKET]   = strMarket;
        params[XT_REQ_STOCK]    = XT_STOCK_ALL;
        params[XT_REQ_COUNT]    = 5;
        params[XT_REQ_META_ID]  = META_ID_L1_QUOTE;

        json fields = json::array();
        for (const char* f : L1_FIELDS)
            fields.push_back(f);
        params[XT_REQ_FIELDS] = fields;

        // 订阅全推 L1 行情, 推送数据由 handleQuotePush → CMirrorDecoder 解码
        CXtQuoteClientPrivate* pImpl = impl.get();
        string strMktCopy = strMarket;
        impl->m_session->subscribe("subscribeQuotesMirror", params,
            [pImpl, strMktCopy](const json& resp) {
                // IO线程只 copy resp, 解码移到 POOL_QUOTE_PARSE
                tku::CExecutorHub::instance()->submit(tku::POOL_QUOTE_PARSE,
                    [pImpl, strMktCopy, respCopy = resp]() {
                        pImpl->handleQuotePush(strMktCopy, respCopy);
                    });
            });

        return true;
    }

    void CXtQuoteClient::unsubscribeMirrorQuoter(const string& strMarket)
    {
        if (!impl->m_bConnected)
            return;

        json params;
        params[XT_REQ_MARKET]  = strMarket;
        params[XT_REQ_STOCK]   = XT_STOCK_ALL;
        params[XT_REQ_META_ID] = META_ID_L1_QUOTE;

        impl->m_session->notify("unsubscribe", params);

        std::lock_guard<std::mutex> lk(impl->m_subMutex);
        impl->m_subscribedMarkets.erase(strMarket);
    }

    bool CXtQuoteClient::requestFutureList(const string& strMarket, r_int64 nDate)
    {
        if (!impl->m_bConnected)
            return false;

        json params;
        params["stockList"]  = true;
        params[XT_REQ_MARKET]     = strMarket;
        params[XT_REQ_META_ID]    = META_ID_STOCK_LIST;
        params[XT_REQ_STOCK]      = XT_STOCK_ALL;
        params[XT_REQ_PERIOD]     = XT_PERIOD_ONE_DAY;
        params[XT_REQ_TIMETAG]    = dateToMs(nDate);
        params[XT_REQ_COMPRESS]   = true;

        // 期货合约列表: 列式解码, 提取期货特有字段
        unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr> instruments;
        std::string strLabel = "requestFutureList_" + strMarket;
        if (!impl->requestFutureListFast(strLabel.c_str(), "requestByDaily",
                                         params, strMarket, instruments))
            return false;

        tkd::CInstrumentCenter::instance()->setFutureInstruments(instruments);
        return true;
    }

    bool CXtQuoteClient::subscribeFutureQuoter(const string& strMarket)
    {
        if (!impl->m_bConnected)
            return false;

        {
            std::lock_guard<std::mutex> lk(impl->m_subMutex);
            if (!m_subscribedFutureMarkets.insert(strMarket).second)
                return true;
        }

        // 构造 subscribeQuotesMirror 订阅参数 (对齐 subscribeMirrorQuoter)
        json params;
        params[XT_REQ_MARKET]   = strMarket;
        params[XT_REQ_STOCK]    = XT_STOCK_ALL;
        params[XT_REQ_COUNT]    = 5;
        params[XT_REQ_META_ID]  = META_ID_L1_QUOTE;

        json fields = json::array();
        for (const char* f : L1_FIELDS)
            fields.push_back(f);
        params[XT_REQ_FIELDS] = fields;

        // 订阅期货全推 L1 行情, 推送数据由 handleFutureQuotePush → CFutureMirrorDecoder 解码
        CXtQuoteClientPrivate* pImpl = impl.get();
        string strMktCopy = strMarket;
        impl->m_session->subscribe("subscribeQuotesMirror", params,
            [pImpl, strMktCopy](const json& resp) {
                // IO线程只 copy resp, 解码移到 POOL_QUOTE_PARSE
                tku::CExecutorHub::instance()->submit(tku::POOL_QUOTE_PARSE,
                    [pImpl, strMktCopy, respCopy = resp]() {
                        pImpl->handleFutureQuotePush(strMktCopy, respCopy);
                    });
            });

        return true;
    }

    void CXtQuoteClient::unsubscribeFutureQuoter(const string& strMarket)
    {
        if (!impl->m_bConnected)
            return;

        json params;
        params[XT_REQ_MARKET]  = strMarket;
        params[XT_REQ_STOCK]   = XT_STOCK_ALL;
        params[XT_REQ_META_ID] = META_ID_L1_QUOTE;

        impl->m_session->notify("unsubscribe", params);

        std::lock_guard<std::mutex> lk(impl->m_subMutex);
        m_subscribedFutureMarkets.erase(strMarket);
        m_futureMirrorDecoders.erase(strMarket);
    }

    boost::signals2::connection CXtQuoteClient::connectFuturePriceChanged(
        std::function<void(const vector<tks::CFutureInstrumentPricePtr>&)> slot)
    {
        return m_sigFuturePriceChanged.connect(slot);
    }

    bool CXtQuoteClient::requestETFList(const string& strMarket, r_int64 nDate)
    {
        if (!impl->m_bConnected)
            return false;

        json params;
        params["stockList"]  = true;
        params[XT_REQ_MARKET]     = strMarket;
        params[XT_REQ_META_ID]    = META_ID_ETF_LIST;
        params[XT_REQ_STOCK]      = XT_STOCK_ALL;
        params[XT_REQ_PERIOD]     = XT_PERIOD_ONE_DAY;
        params[XT_REQ_TIMETAG]    = dateToMs(nDate);
        params[XT_REQ_COMPRESS]   = true;

        // ETF 响应是行式 BSON (zlib 压缩, 无 p4delta 列压缩)
        // 流式解析: zlib 解压 → 直接遍历 BSON 行 → 提取 13 个字段, 不建 JSON 树
        std::string strLabel = "requestETFList_" + strMarket;
        using clock = std::chrono::steady_clock;
        clock::time_point t0 = clock::now();
        std::vector<json> resp = impl->m_session->requestAll("requestByDaily", params);
        clock::time_point t1 = clock::now();
        if (resp.empty())
        {
            LOGI("[DATA] {}: net={}ms shards=0 (empty)",
                 strLabel,
                 std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count());
            return false;
        }

        // ── BSON 行解析辅助 (内联, 避免 JSON 树开销) ──────────────────
        std::function<r_uint32(const r_uint8*)> readU32 = [](const r_uint8* p) -> r_uint32 {
            return static_cast<r_uint32>(p[0]) | (static_cast<r_uint32>(p[1]) << 8)
                 | (static_cast<r_uint32>(p[2]) << 16) | (static_cast<r_uint32>(p[3]) << 24);
        };
        std::function<r_int32(const r_uint8*)> readI32 = [](const r_uint8* p) -> r_int32 {
            return static_cast<r_int32>(static_cast<r_uint32>(p[0])
                 | (static_cast<r_uint32>(p[1]) << 8)
                 | (static_cast<r_uint32>(p[2]) << 16)
                 | (static_cast<r_uint32>(p[3]) << 24));
        };
        std::function<double(const r_uint8*)> readDouble = [](const r_uint8* p) -> double {
            double v; std::memcpy(&v, p, 8); return v;
        };
        std::function<r_int64(const r_uint8*)> readI64 = [](const r_uint8* p) -> r_int64 {
            return static_cast<r_int64>(static_cast<r_uint64>(p[0])
                 | (static_cast<r_uint64>(p[1]) << 8)
                 | (static_cast<r_uint64>(p[2]) << 16)
                 | (static_cast<r_uint64>(p[3]) << 24)
                 | (static_cast<r_uint64>(p[4]) << 32)
                 | (static_cast<r_uint64>(p[5]) << 40)
                 | (static_cast<r_uint64>(p[6]) << 48)
                 | (static_cast<r_uint64>(p[7]) << 56));
        };
        std::function<r_uint32(const r_uint8*, const r_uint8*)> cstrLen = [](const r_uint8* p, const r_uint8* pEnd) -> r_uint32 {
            const r_uint8* s = p;
            while (p < pEnd && *p != 0) ++p;
            return static_cast<r_uint32>(p - s);
        };
        // 跳过 BSON value (已读过 type + key)
        std::function<void(const r_uint8*&, const r_uint8*, r_uint8)> skipValue = [](const r_uint8*& p, const r_uint8* pEnd, r_uint8 type) {
            switch (type) {
            case 0x01: case 0x12: p += 8; break;  // double, int64
            case 0x02: { r_uint32 l = p[0] | (p[1]<<8) | (p[2]<<16) | (p[3]<<24); p += 4; p += l; break; } // string
            case 0x03: case 0x04: { r_uint32 s = p[0] | (p[1]<<8) | (p[2]<<16) | (p[3]<<24); p += s; break; } // doc/array
            case 0x05: { r_uint32 l = p[0] | (p[1]<<8) | (p[2]<<16) | (p[3]<<24); p += 4; p += 1; p += l; break; } // binary
            case 0x08: p += 1; break;  // bool
            case 0x10: p += 4; break;  // int32
            default: p = pEnd; break;
            }
        };

        // ── 逐分片流式解析 ────────────────────────────────────────────
        unordered_map<r_uint64, tks::CETFDetailPtr> etfList;
        unordered_map<r_uint64, vector<tkd::CInstrumentCenter::SETFComponentStock> > allComponents;
        r_uint32 nTotalRows = 0;
        clock::time_point tDecode = clock::now();

        for (const json& shard : resp)
        {
            if (shard.empty())
                continue;

            // 非压缩分片: 跳过 (ETF 都是 "Z" 压缩)
            if (!shard.contains(XT_RSP_ZLIB))
                continue;

            // zlib 解压 → BSON 字节
            std::vector<r_uint8> bsonBuf;
            if (!XtDataDecoder::decompressZlib(shard, bsonBuf))
                continue;

            const r_uint8* p = bsonBuf.data();
            const r_uint8* pEnd = p + bsonBuf.size();
            if (bsonBuf.size() < 5)
                continue;

            // 顶层 BSON 文档: int32 size + elements + 0x00
            r_uint32 topSize = readU32(p); p += 4;

            // 遍历顶层元素 (每行是一个 BSON_DOCUMENT, key 是 "0","1",...)
            while (p < pEnd && *p != 0x00)
            {
                r_uint8 topType = *p; ++p;
                r_uint32 topKeyLen = cstrLen(p, pEnd);
                p += topKeyLen + 1;

                if (topType != 0x03) // BSON_DOCUMENT
                {
                    skipValue(p, pEnd, topType);
                    continue;
                }

                // 行文档: int32 size + fields + 0x00
                const r_uint8* pRow = p;
                r_uint32 rowSize = readU32(p); p += 4;
                const r_uint8* rowEnd = pRow + rowSize - 4;

                tks::CETFDetailPtr ptrETF = boost::make_shared<tks::CETFDetail>();
                ptrETF->m_etfExchID = strMarket;

                // 遍历行内字段
                while (p < rowEnd && *p != 0x00)
                {
                    r_uint8 fType = *p; ++p;
                    const char* fKey = reinterpret_cast<const char*>(p);
                    r_uint32 fKeyLen = cstrLen(p, rowEnd);
                    p += fKeyLen + 1;

                    r_int32 nField = atoi(fKey);

                    switch (fType)
                    {
                    case 0x02: // BSON_STRING
                    {
                        r_uint32 sLen = readU32(p); p += 4;
                        const char* strPtr = reinterpret_cast<const char*>(p);
                        p += sLen; // string + 0x00
                        if (nField == XT_ETF_CR_FIELD_CODE && sLen > 1)
                            ptrETF->m_etfCode.assign(strPtr, sLen - 1);
                        else if (nField == XT_ETF_CR_FIELD_NAME && sLen > 1)
                            ptrETF->m_etfName.assign(strPtr, sLen - 1);
                    } break;
                    case 0x01: // BSON_DOUBLE
                    {
                        double val = readDouble(p); p += 8;
                        switch (nField) {
                        case XT_ETF_CR_FIELD_CASH_BALANCE:   ptrETF->m_cashBalance = val; break;
                        case XT_ETF_CR_FIELD_NAV_PER_CU:     ptrETF->m_navPerCU = val; break;
                        case XT_ETF_CR_FIELD_NAV:            ptrETF->m_nav = val; break;
                        case XT_ETF_CR_FIELD_ECC:            ptrETF->m_ecc = val; break;
                        case XT_ETF_CR_FIELD_MAX_CASH_RATIO: ptrETF->m_maxCashRatio = val; break;
                        case XT_ETF_CR_FIELD_CREATION_LIMIT: ptrETF->m_creationLimit = static_cast<r_int64>(val); break;
                        case XT_ETF_CR_FIELD_REDEMPTION_LIMIT: ptrETF->m_redemptionLimit = static_cast<r_int64>(val); break;
                        }
                    } break;
                    case 0x10: // BSON_INT32
                    {
                        r_int32 val = readI32(p); p += 4;
                        switch (nField) {
                        case XT_ETF_CR_FIELD_PUBLISH:        ptrETF->m_needPublish = val; break;
                        case XT_ETF_CR_FIELD_CU:             ptrETF->m_reportUnit = val; break;
                        case XT_ETF_CR_FIELD_CAN_CREATION:   ptrETF->m_enableCreation = val; break;
                        case XT_ETF_CR_FIELD_CAN_REDEMPTION: ptrETF->m_enableRedemption = val; break;
                        }
                    } break;
                    case 0x12: // BSON_INT64
                    {
                        r_int64 val = readI64(p); p += 8;
                        switch (nField) {
                        case XT_ETF_CR_FIELD_CREATION_LIMIT:   ptrETF->m_creationLimit = val; break;
                        case XT_ETF_CR_FIELD_REDEMPTION_LIMIT: ptrETF->m_redemptionLimit = val; break;
                        }
                    } break;
                    case 0x04: // BSON_ARRAY — 成分股列表
                    {
                        if (nField == XT_ETF_CR_FIELD_COMPONENTS)
                        {
                            const r_uint8* pArr = p;
                            r_uint32 arrSize = readU32(p); p += 4;

                            // 边界检查: 数组不能超出行文档范围 (rowEnd=pRow+rowSize-4, 实际行末=pRow+rowSize)
                            if (arrSize < 5 || pArr + arrSize > rowEnd + 4)
                            {
                                p = (pArr + arrSize <= rowEnd) ? (pArr + arrSize) : rowEnd;
                                break;
                            }
                            const r_uint8* pArrEnd = pArr + arrSize - 4;

                            vector<tkd::CInstrumentCenter::SETFComponentStock> components;

                            while (p < pArrEnd && *p != 0x00)
                            {
                                r_uint8 elemType = *p; ++p;
                                const char* elemKey = reinterpret_cast<const char*>(p);
                                r_uint32 elemKeyLen = cstrLen(p, pArrEnd);
                                p += elemKeyLen + 1;

                                if (elemType == 0x03) // BSON_DOCUMENT — 单只成分股
                                {
                                    const r_uint8* pComp = p;
                                    r_uint32 compSize = readU32(p); p += 4;
                                    // 边界检查: 成分股文档不能超出数组范围 (pArrEnd=pArr+arrSize-4)
                                    if (compSize < 5 || pComp + compSize > pArrEnd + 4)
                                    {
                                        p = (pComp + compSize <= pArrEnd) ? (pComp + compSize) : pArrEnd;
                                        continue;
                                    }
                                    const r_uint8* pCompEnd = pComp + compSize - 4;

                                    tkd::CInstrumentCenter::SETFComponentStock cs;

                                    while (p < pCompEnd && *p != 0x00)
                                    {
                                        r_uint8 cType = *p; ++p;
                                        const char* cKey = reinterpret_cast<const char*>(p);
                                        r_uint32 cKeyLen = cstrLen(p, pCompEnd);
                                        p += cKeyLen + 1;
                                        r_int32 cField = atoi(cKey);

                                        switch (cType)
                                        {
                                        case 0x02: // STRING
                                        {
                                            r_uint32 sLen = readU32(p); p += 4;
                                            const char* strPtr = reinterpret_cast<const char*>(p);
                                            p += sLen;
                                            if (cField == XT_ETF_COMP_FIELD_CODE && sLen > 1) cs.strCode.assign(strPtr, sLen - 1);
                                            else if (cField == XT_ETF_COMP_FIELD_NAME && sLen > 1) cs.strName.assign(strPtr, sLen - 1);
                                        } break;
                                        case 0x10: // INT32
                                        {
                                            r_int32 val = readI32(p); p += 4;
                                            if (cField == XT_ETF_COMP_FIELD_VOLUME) cs.nVolume = val;
                                            else if (cField == XT_ETF_COMP_FIELD_CASH_SUB) cs.nCashSubFlag = val;  // 现金替代标志
                                            else if (cField == XT_ETF_COMP_FIELD_MARKET)
                                            {
                                                // XT_ETF_COMP_MARKET_SH=SH, SZ=SZ, HK=HK, BJ=BJ
                                                if (val == XT_ETF_COMP_MARKET_SH)      cs.strMarket = MARKET_SHANGHAI.str;
                                                else if (val == XT_ETF_COMP_MARKET_SZ) cs.strMarket = MARKET_SHENZHEN.str;
                                                else               cs.strMarket = strMarket;
                                            }
                                        } break;
                                        default:
                                            skipValue(p, pCompEnd, cType);
                                            break;
                                        }
                                    }

                                    p = pComp + compSize; // 跳过整个成分股文档

                                    if (!cs.strCode.empty())
                                    {
                                        if (cs.strMarket.empty())
                                            cs.strMarket = strMarket;
                                        components.push_back(std::move(cs));
                                    }
                                }
                                else
                                {
                                    skipValue(p, pArrEnd, elemType);
                                }
                            }

                            p = pArr + arrSize; // 跳过整个数组

                            // 收集成分股 (循环后批量存储, 避免逐条加锁)
                            if (!components.empty())
                            {
                                r_uint64 uETFKey = tks::CETFDetail::genHashKey(ptrETF->m_etfExchID, ptrETF->m_etfCode);
                                allComponents[uETFKey] = std::move(components);
                            }
                        }
                        else
                        {
                            skipValue(p, rowEnd, fType);
                        }
                    } break;
                    default:
                        skipValue(p, rowEnd, fType);
                        break;
                    }
                }

                // 确保 p 跳过整个行文档
                p = pRow + rowSize;
                if (p < pEnd && *p == 0x00) ++p; // 行文档终止符 (已在 rowSize 内, 此处保险)

                // "S" 字段回退: atoi("S")=0, 可能是代码字符串
                // (已在 case 0x02 nField==0 处理, 此处无需额外处理)

                if (!ptrETF->m_etfCode.empty())
                {
                    r_uint64 nKey = tks::CETFDetail::genHashKey(ptrETF->m_etfExchID, ptrETF->m_etfCode);
                    etfList[nKey] = ptrETF;
                    ++nTotalRows;
                }
            }
        }

        clock::time_point t2 = clock::now();
        LOGI("[DATA] {}: net={}ms decode={}ms shards={} rows={}",
             strLabel,
             std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count(),
             std::chrono::duration_cast<std::chrono::milliseconds>(t2 - tDecode).count(),
             resp.size(), nTotalRows);

        if (etfList.empty())
            return false;

        tkd::CInstrumentCenter* pCenter = tkd::CInstrumentCenter::instance();
        pCenter->setETFList(strMarket, etfList);
        pCenter->setETFComponentsBatch(allComponents);
        pCenter->notifyETFDataChanged();
        return true;
    }

    // ====================================================================
    //  K线数据接口 (仅 proxy 集中行情模式)
    // ====================================================================

    bool CXtQuoteClient::requestDailyKLine(const string& strMarket, const string& strCode,
                                           r_int64 nStartDate, r_int64 nEndDate)
    {
        if (impl->m_eMode != XTQM_CENTRALIZED || !impl->m_bLogined)
        {
            LOGW("[DATA] requestDailyKLine: proxy mode required (mode={} logined={})",
                 static_cast<r_int32>(impl->m_eMode), impl->m_bLogined);
            return false;
        }

        // 构造请求参数 (参考 CPyProxyQuoteClient::queryKlineDataFromNetByMarket)
        json params;
        params["requestId"]       = 1;
        params[XT_REQ_META_ID]    = META_ID_L1_KLINE;
        params[XT_REQ_COUNT]      = std::numeric_limits<r_int32>::max();
        params[XT_REQ_PERIOD]     = XT_PERIOD_ONE_DAY;
        params[XT_REQ_MARKET]     = strMarket;
        params[XT_REQ_STOCK]      = strCode;
        params[XT_REQ_START_TIME] = dateToMs(nStartDate);
        r_int64 nEndTimeMs = dateToMs(nEndDate);
        params[XT_REQ_END_TIME]   = nEndTimeMs;
        params[XT_REQ_TIMETAG]    = nEndTimeMs;
        params[XT_REQ_COMPRESS]   = true;

        // 多分片请求
        using clock = std::chrono::steady_clock;
        clock::time_point t0 = clock::now();
        std::vector<json> resp = impl->m_session->requestAll("requestByCount", params);
        clock::time_point t1 = clock::now();
        if (resp.empty())
        {
            LOGI("[DATA] requestDailyKLine({}{}): requestAll={}ms shards=0",
                 strMarket, strCode,
                 std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count());
            return false;
        }

        // 逐分片解码 K线
        r_uint64 uKey = tkq::stockHash(strMarket, strCode);
        map<r_int32, tks::CDailyKLinePtr> klineMap;
        r_uint32 nTotalRows = 0;

        for (const json& shard : resp)
        {
            if (shard.empty()) continue;
            // 诊断: 打印分片的字段
            if (nTotalRows == 0)
            {
                string fields;
                for (const jsoncons::json::key_value_type& m : shard.object_range())
                    fields += m.key() + ",";
            }
            // requestAll 返回的每个分片含 "Z"(zlib) 或 "B"(非zlib) 压缩字段
            if (!shard.contains("Z") && !shard.contains("B")) continue;

            std::vector<XtDataDecoder::KLineRow> rows = XtDataDecoder::decodeKLine(shard);
            for (const XtDataDecoder::KLineRow& row : rows)
            {
                r_int32 tradeDate = msToDate(row.time);
                if (tradeDate <= 0) continue;

                tks::CDailyKLinePtr ptrK = boost::make_shared<tks::CDailyKLine>();
                ptrK->m_dOpen    = row.open;
                ptrK->m_dColse   = row.close;
                ptrK->m_dLowest  = row.low;
                ptrK->m_dHighest = row.high;
                ptrK->m_dVolume  = static_cast<double>(row.volume);
                ptrK->m_dAmount  = row.amount;
                klineMap[tradeDate] = ptrK;
                ++nTotalRows;
            }
        }

        clock::time_point t2 = clock::now();
        LOGI("[DATA] requestDailyKLine({}{}): request={}ms decode={}ms shards={} rows={}",
             strMarket, strCode,
             std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count(),
             std::chrono::duration_cast<std::chrono::milliseconds>(t2 - t1).count(),
             resp.size(), nTotalRows);

        if (klineMap.empty())
            return false;

        // 增量合并到 DataCenter
        unordered_map<r_uint64, map<r_int32, tks::CDailyKLinePtr> > updateMap;
        updateMap[uKey] = std::move(klineMap);
        tkd::CInstrumentCenter::instance()->updateDailyKLines(updateMap);
        return true;
    }

    bool CXtQuoteClient::subscribeTimeShareKLine(const string& strMarket, const string& strCode)
    {
        if (impl->m_eMode != XTQM_CENTRALIZED || !impl->m_bLogined)
        {
            LOGW("[SUB] subscribeTimeShareKLine: proxy mode required");
            return false;
        }

        string strKey = strMarket + ":" + strCode;
        {
            std::lock_guard<std::mutex> lk(impl->m_subMutex);
            if (!impl->m_subscribedTimeShare.insert(strKey).second)
                return true; // 已订阅
        }

        // 构造订阅参数 (参考 CPyProxyQuoteClient::subscribeRealTimeKLine)
        // startTime = 最大交易日 00:00 (ms), timeTag = 最大交易日 16:10 (ms)
        bool bFuture = isFutureMarket(strMarket);
        r_int64 nMaxTradeDate = bFuture
            ? tkd::CInstrumentCenter::instance()->getMaxFutureTradeDate()
            : tkd::CInstrumentCenter::instance()->getMaxStockTradeDate();
        r_int64 nTodayStart = dateToMs(nMaxTradeDate);

        json params;
        params["requestId"]     = 1;
        params[XT_REQ_MARKET]   = strMarket;
        params[XT_REQ_STOCK]    = strCode;
        params[XT_REQ_META_ID]  = META_ID_L1_KLINE;  // 分时K线 (参考 CPyProxyQuoteClient)
        params[XT_REQ_COUNT]    = bFuture ? 600 : 240;  // 期货最多555分钟, 股票240
        params[XT_REQ_PERIOD]   = XT_PERIOD_ONE_MINUTE;
        params[XT_REQ_START_TIME] = bFuture ? (nTodayStart - 3 * 3600 * 1000) : nTodayStart;  // 期货从前一天21:00开始
        params[XT_REQ_TIMETAG]  = nTodayStart + 16 * 3600 * 1000 + 10 * 60 * 1000; // 今天16:10 (参考 demo)

        // 订阅推送
        CXtQuoteClientPrivate* pImpl = impl.get();
        string strMktCopy = strMarket;
        string strCodeCopy = strCode;
        impl->m_session->subscribe("subscribeByCount", params,
            [pImpl, strMktCopy, strCodeCopy](const json& resp) {
                // IO线程只 copy resp, 解码移到 POOL_QUOTE_PARSE
                tku::CExecutorHub::instance()->submit(tku::POOL_QUOTE_PARSE,
                    [pImpl, strMktCopy, strCodeCopy, respCopy = resp]() {
                        pImpl->handleKLinePush(strMktCopy, strCodeCopy, XT_PERIOD_ONE_MINUTE, respCopy);
                    });
            });

        LOGI("[SUB] subscribeTimeShareKLine({}{}): subscribed", strMarket, strCode);
        return true;
    }

    void CXtQuoteClient::unsubscribeTimeShareKLine(const string& strMarket, const string& strCode)
    {
        if (!impl->m_bConnected)
            return;

        string strKey = strMarket + ":" + strCode;
        {
            std::lock_guard<std::mutex> lk(impl->m_subMutex);
            if (impl->m_subscribedTimeShare.erase(strKey) == 0)
                return;
        }

        json params;
        params[XT_REQ_MARKET]  = strMarket;
        params[XT_REQ_STOCK]   = strCode;
        params[XT_REQ_META_ID] = META_ID_L1_KLINE;
        params[XT_REQ_PERIOD]  = XT_PERIOD_ONE_MINUTE;

        impl->m_session->notify("unsubscribe", params);
        LOGI("[SUB] unsubscribeTimeShareKLine({}{}): unsubscribed", strMarket, strCode);
    }

    bool CXtQuoteClient::subscribeDailyKLine(const string& strMarket, const string& strCode)
    {
        if (impl->m_eMode != XTQM_CENTRALIZED || !impl->m_bLogined)
        {
            LOGW("[SUB] subscribeDailyKLine: proxy mode required");
            return false;
        }

        string strKey = strMarket + ":" + strCode;
        {
            std::lock_guard<std::mutex> lk(impl->m_subMutex);
            if (!impl->m_subscribedDaily.insert(strKey).second)
                return true;  // 已订阅
        }

        bool bFuture = (strMarket == "SHFE" || strMarket == "DCE" || strMarket == "CZCE" ||
                        strMarket == "CFFEX" || strMarket == "INE" || strMarket == "GFEX");

        r_int64 nMaxTradeDate = bFuture
            ? tkd::CInstrumentCenter::instance()->getMaxFutureTradeDate()
            : tkd::CInstrumentCenter::instance()->getMaxStockTradeDate();
        r_int64 nTodayStart = dateToMs(nMaxTradeDate);

        json params;
        params["requestId"]     = 1;
        params[XT_REQ_MARKET]   = strMarket;
        params[XT_REQ_STOCK]    = strCode;
        params[XT_REQ_META_ID]  = META_ID_L1_KLINE;
        params[XT_REQ_COUNT]    = 500;  // 500 个交易日历史
        params[XT_REQ_PERIOD]   = XT_PERIOD_ONE_DAY;
        params[XT_REQ_START_TIME] = nTodayStart - 365 * 24 * 3600LL * 1000LL;  // 一年前
        params[XT_REQ_TIMETAG]  = nTodayStart + 16 * 3600 * 1000 + 10 * 60 * 1000;
        params[XT_REQ_COMPRESS] = true;

        CXtQuoteClientPrivate* pImpl = impl.get();
        string strMktCopy = strMarket;
        string strCodeCopy = strCode;
        impl->m_session->subscribe("subscribeByCount", params,
            [pImpl, strMktCopy, strCodeCopy](const json& resp) {
                tku::CExecutorHub::instance()->submit(tku::POOL_QUOTE_PARSE,
                    [pImpl, strMktCopy, strCodeCopy, respCopy = resp]() {
                        pImpl->handleKLinePush(strMktCopy, strCodeCopy, XT_PERIOD_ONE_DAY, respCopy);
                    });
            });

        LOGI("[SUB] subscribeDailyKLine({}{}): subscribed", strMarket, strCode);
        return true;
    }

    void CXtQuoteClient::unsubscribeDailyKLine(const string& strMarket, const string& strCode)
    {
        if (!impl->m_bConnected)
            return;

        string strKey = strMarket + ":" + strCode;
        {
            std::lock_guard<std::mutex> lk(impl->m_subMutex);
            if (impl->m_subscribedDaily.erase(strKey) == 0)
                return;
        }

        json params;
        params[XT_REQ_MARKET]  = strMarket;
        params[XT_REQ_STOCK]   = strCode;
        params[XT_REQ_META_ID] = META_ID_L1_KLINE;
        params[XT_REQ_PERIOD]  = XT_PERIOD_ONE_DAY;

        impl->m_session->notify("unsubscribe", params);
        LOGI("[SUB] unsubscribeDailyKLine({}{}): unsubscribed", strMarket, strCode);
    }

    bool CXtQuoteClient::subscribeAllDailyKLine(const string& strMarket)
    {
        if (impl->m_eMode != XTQM_CENTRALIZED || !impl->m_bLogined)
        {
            LOGW("[SUB] subscribeAllDailyKLine: proxy mode required");
            return false;
        }

        {
            std::lock_guard<std::mutex> lk(impl->m_subMutex);
            if (!impl->m_subscribedAllDaily.insert(strMarket).second)
                return true; // 已订阅
        }

        // 构造请求参数: startTime = 市场最大交易日, 用 requestByCount 主动获取历史数据
        r_int64 nMaxDate = tkd::CInstrumentCenter::instance()->getMaxStockTradeDate();
        r_int64 nStartTimeMs = (nMaxDate > 0) ? dateToMs(nMaxDate) : 0;

        json params;
        params["requestId"]     = 1;
        params[XT_REQ_MARKET]   = strMarket;
        params[XT_REQ_STOCK]    = XT_STOCK_ALL;
        params[XT_REQ_META_ID]  = META_ID_L1_KLINE;
        params[XT_REQ_COUNT]    = std::numeric_limits<r_int32>::max();
        params[XT_REQ_PERIOD]   = XT_PERIOD_ONE_DAY;
        params[XT_REQ_START_TIME] = nStartTimeMs;
        params[XT_REQ_TIMETAG]  = nStartTimeMs;
        params[XT_REQ_COMPRESS] = true;

        CXtQuoteClientPrivate* pImpl = impl.get();
        string strMktCopy = strMarket;

        // 用 requestByCount 同步获取历史日线 (requestAll 返回多分片)
        std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
        std::vector<json> resp = impl->m_session->requestAll("requestByCount", params);
        std::chrono::steady_clock::time_point t1 = std::chrono::steady_clock::now();
        r_int64 ms = std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
        LOGI("[SUB] subscribeAllDailyKLine({}): requestByCount={}ms shards={} startTime={} maxDate={}",
             strMarket, ms, resp.size(), nStartTimeMs, nMaxDate);

        // 逐分片处理
        r_uint32 nTotalRows = 0;
        for (const json& shard : resp)
        {
            if (shard.empty()) continue;
            pImpl->handleKLinePush(strMktCopy, XT_STOCK_ALL, XT_PERIOD_ONE_DAY, shard);
        }

        LOGI("[SUB] subscribeAllDailyKLine({}): subscribed, startTime={} (maxDate={})",
             strMarket, nStartTimeMs, nMaxDate);
        return true;
    }

    boost::signals2::connection CXtQuoteClient::connectTimeShareKLine(
        std::function<void(const string&, const string&,
                           const vector<tks::CTimeShareKLinePtr>&)> slot)
    {
        return impl->m_sigTimeShareKLine.connect(slot);
    }

    void CXtQuoteClient::init()
    {
        // 1. Request trade dates (SH)
        requestTradeDates(MARKET_SHANGHAI.str);

        // 2. Get max trade date
        r_int64 nMaxDate = tkd::CInstrumentCenter::instance()->getMaxStockTradeDate();
        if (nMaxDate == 0)
            return;

        // 3. Request stock list (SH + SZ)
        requestStockList(MARKET_SHANGHAI.str, nMaxDate);
        requestStockList(MARKET_SHENZHEN.str, nMaxDate);

        // 4. Request ETF list
        requestETFList(MARKET_SHANGHAI.str, nMaxDate);
        requestETFList(MARKET_SHENZHEN.str, nMaxDate);
    }

}
