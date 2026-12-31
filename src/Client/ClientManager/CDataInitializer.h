/****************************************************************************
 *  @brief  ：数据初始化器 - 启动时按步骤初始化各类数据
 *           行情数据、交易数据等，支持异步执行 + 进度回调 + 状态机
 *  @author  hxp
 *  @date   : 2026.11.16
 ****************************************************************************/

#ifndef __TKSC_CLIENTMANAGER_CDATAINITIALIZER_H__
#define __TKSC_CLIENTMANAGER_CDATAINITIALIZER_H__

#include <utils/Template/CAutoSingletonT.h>
#include <boost/signals2.hpp>

namespace tksc
{
    /// 初始化进度信息
    struct DLL_TRANS_CLIENTMANAGER DataInitProgress
    {
        r_int32    nStep{0};
        r_int32    nTotalSteps{0};
        string strStage;
        string strMessage;
    };

    /// 初始化状态
    enum DLL_TRANS_CLIENTMANAGER DataInitState
    {
        DS_IDLE          = 0,   ///< 未开始
        DS_RUNNING       = 1,   ///< 正在初始化
        DS_DONE          = 2,   ///< 已从服务器成功加载（不可重复）
        DS_CACHE_LOADED  = 5,   ///< 仅从缓存加载, 待服务器连接后刷新
        DS_FAILED        = 3,   ///< 失败（可重试）
        DS_CANCELED      = 4,   ///< 已取消
    };

    /// 数据初始化器 (单例)
    /// 状态机：IDLE → RUNNING → DONE/FAILED/CANCELED
    /// DONE 状态下 start() 直接返回，不重复初始化
    class DLL_TRANS_CLIENTMANAGER CDataInitializer : public tku::CAutoSingletonT<CDataInitializer>
    {
    public:
        using ProgressCallback = std::function<void(const DataInitProgress&)>;
        using CompleteCallback  = std::function<void(bool bSuccess, const string& strError)>;

        CDataInitializer();
        virtual ~CDataInitializer();

        void setProgressCallback(ProgressCallback cb);
        void setCompleteCallback(CompleteCallback cb);

        /// 异步启动（IDLE/FAILED/CANCELED → RUNNING，DONE 直接返回）
        void start();

        /// 同步执行（阻塞直到完成）
        bool run();

        /// 当前状态
        DataInitState state() const;

        /// 是否已完成（服务器数据已加载, 不可重复初始化）
        bool isDone() const;

        /// 是否仅缓存加载完成（待服务器连接后刷新）
        bool isCacheLoaded() const;

        /// 是否正在运行
        bool isRunning() const;

        /// 取消初始化
        void cancel();

        /// 重置为 IDLE（允许重新初始化，清除 DONE 状态）
        void reset();

        /// 按市场选择初始化 (启动时调用, 按勾选的市场遍历)
        void doInitializeByMarkets();

        /// 增量初始化指定市场 (中途勾选期货时调用)
        /// @param markets 需要初始化的市场代码列表
        void initializeMarkets(const std::vector<string>& markets);

        /// 标记市场为已初始化并持久化
        void markMarketInitialized(const string& strMarket);

    private:
        bool doInitialize();
        void reportProgress(r_int32 nStep, r_int32 nTotalSteps,
                            const string& strStage, const string& strMessage);
        void reportComplete(bool bSuccess, const string& strError);

        // ── 合约列表本地缓存 ──
        bool saveStockListCache(const string& strMarket, r_int64 nDate);
        bool loadStockListCache(const string& strMarket, r_int64 nDate);
        // ── ETF 清单本地缓存 ──
        bool saveETFListCache(const string& strMarket, r_int64 nDate);
        bool loadETFListCache(const string& strMarket, r_int64 nDate);
        // ── 期货合约列表本地缓存 ──
        bool saveFutureListCache(const string& strMarket, r_int64 nDate);
        bool loadFutureListCache(const string& strMarket, r_int64 nDate);
        // ── 缓存路径 + 清理 ──
        string cacheFilePath(const string& strMarket, r_int64 nDate, const string& strType) const;
        void cleanOldCacheFiles(const string& strMarket, r_int64 nDate) const;
        r_int64 findLatestCacheDate(const string& strMarket, const string& strTypePrefix) const;

        ProgressCallback   m_onProgress;
        CompleteCallback   m_onComplete;
        volatile DataInitState m_eState;
        volatile bool      m_bCancel;
        bool               m_bOfflineMode;  // 上次初始化是否使用了离线缓存
        bool               m_bServerRefreshTried;  // 缓存→服务器刷新已尝试过 (防止服务器不通时死循环)
        boost::signals2::connection m_stockTradeDateConn;
        boost::signals2::connection m_futureTradeDateConn;
        boost::signals2::connection m_globalTradeDateConn;
        boost::signals2::connection m_timeShareSubConn;
        boost::signals2::connection m_dailyKLineSubConn;
        boost::signals2::connection m_dailyKLineReqConn;
    };
}

#endif
