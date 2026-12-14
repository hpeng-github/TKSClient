#ifndef __TKC_UI_STATUSBAR_CSTATUSBARMANAGER_H__
#define __TKC_UI_STATUSBAR_CSTATUSBARMANAGER_H__

#include <QWidget/BaseWidget/CWidget.h>
#include <QVariantAnimation>
#include <QRect>
#include <QList>
#include <QDateTime>
#include <QFontMetrics>
#include <unordered_set>
#include <mutex>
#include <boost/signals2.hpp>
#include <Quote/tks_QuoteStructs_Def.h>
#include <UiResource/CThemeDef.h>
#include <Client/ClientManager/CClientManager.h>

namespace tkc
{
    struct IndexItem
    {
        QString name;
        QString value;
        QString change;     // 涨跌额
        QString changePct;
        tkb::EThemeColor colorID; // 涨跌颜色ID
    };

    struct WatchItem
    {
        QString name;
        QString price;
        QString change;     // 涨跌额
        QString changePct;
        tkb::EThemeColor colorID; // 涨跌颜色ID
        // 缓存宽度 (在 refreshWatchlist 中一次性计算, paintEvent 复用)
        r_int32     nameW = 0;
        r_int32     priceW = 0;
        r_int32     changeW = 0;
        r_int32     changePctW = 0;
    };

    // 状态栏内建简易通知项
    enum ENotifSeverity : r_int32
    {
        NOTIF_SEVERITY_INFO  = 0,  // 提示
        NOTIF_SEVERITY_WARN  = 1,  // 警告
        NOTIF_SEVERITY_ERROR = 2,  // 错误
    };

    struct NotificationItem
    {
        QString     text;
        QDateTime   time;
        r_int32     severity;
        r_int32     category;
    };

    class DLL_TRANS_STATUSBAR CStatusBarManager : public tkb::CWidget
    {
    public:
        // 行情连接状态
        enum EQuoteConnState
        {
            QUOTE_OFFLINE = 0,   // 未连接
            QUOTE_PARTIAL = 1,   // 部分连接
            QUOTE_ONLINE  = 2,   // 已连接
        };

        CStatusBarManager(QWidget* parent = nullptr);
        virtual ~CStatusBarManager();

        // 行情服务连接状态（由信号驱动）
        void setQuoteConnState(EQuoteConnState eState);
        // 根据真实连接状态更新行情连接显示
        void updateQuoteConnState();

        // 消息通知
        void addMessage(const QString& text, r_int32 severity, r_int32 category);
        void markAllRead();
        void clearMessages();

    protected:
        virtual void paintEvent(QPaintEvent* e) override;
        virtual void timerEvent(QTimerEvent* e) override;
        virtual void mousePressEvent(QMouseEvent* e) override;
        virtual void enterEvent(QEnterEvent* e) override;

    private:
        // 绘制连接状态文字（标签灰 + 状态着色），返回总宽；pRect 输出点击热区
        r_int32 drawStatusText(QPainter& p, r_int32 x, const QString& label,
                           const QString& statusText, const QColor& statClr, QRect* pRect = nullptr);

        // 点击 pill：修改服务地址
        void editQuoteAddress();
        void editTradeAddress();

        // 价格回调脏标记节流
        void onPriceRefreshTick();
        void ensureRefreshTimer();

        // 滚动定时器按需启停 (内容宽度 > 可见宽度时才滚动)
        void ensureScrollTimer(bool bNeedScroll);

    private:
        // 竖向轮播指数
        QList<IndexItem>                            m_indices;
        r_int32                                         m_nCurIndex;
        r_int32                                         m_nIndexTimerID;
        QVariantAnimation                           m_indexAnim;
        qreal                                       m_indexOffset;     // 0=当前, -1=完全滑出

        // 横向滚动自选股
        QList<WatchItem>                            m_watchlist;
        r_int32                                         m_nScrollOffset;
        r_int32                                         m_nScrollTimerID;

        // 时钟定时器 (1s, 仅刷新时钟显示)
        r_int32                                         m_nClockTimerID;

        // 价格回调节流: 脏标记 + 1s 定时器 (替代每次推送直接 refresh+update)
        r_int32                                         m_nRefreshTimerID;
        bool                                        m_bPriceDirty;

        // 服务连接状态
        bool                                        m_bTradeConnected; // Mock：恒 true
        EQuoteConnState                             m_eQuoteConnState; // 行情连接状态
        QRect                                       m_tradeRect;       // 交易 pill 点击热区
        QRect                                       m_quoteRect;       // 行情 pill 点击热区

        // 消息通知（内建简易存储）
        QList<NotificationItem>                     m_notifications;
        r_int32                                         m_nUnread;
        QRect                                       m_bellRect;        // 消息区点击热区
        r_int32                                         m_nCurMsg;         // 当前轮播消息索引
        r_int32                                         m_nMsgTimerID;     // 消息轮播定时器
        QRect                                       m_indexZoneRect;   // 指数区点击热区
        QRect                                       m_watchZoneRect;   // 自选区点击热区

        // 布局参数
        static const r_int32 LEFT_W = 300;              // 指数区宽度

        // 缓存字体度量 (避免 paintEvent 中反复构造, 深层调用栈下减少栈开销)
        QFontMetrics                               m_fmLabel;
        QFontMetrics                               m_fmValue;

        // 真实数据订阅
        void refreshIndices();
        void refreshWatchlist();
        std::vector<r_uint64>                      m_indexKeys;         // 指数 stock keys
        boost::signals2::scoped_connection         m_indexPriceConn;
        boost::signals2::scoped_connection         m_watchlistChangedConn;
        boost::signals2::scoped_connection         m_watchlistPriceConn;

        // 期货指数 (域切换到 TKSD_FUTURE 时显示)
        void refreshFutureIndices();
        void rebuildFutureIndexKeys();             // 从 CInstrumentCenter 找主力合约
        QList<IndexItem>                           m_stockIndices;      // 股票指数备份
        QList<IndexItem>                           m_futureIndices;     // 期货指数
        std::vector<r_uint64>                      m_futureIndexKeys;   // 期货指数 keys
        std::unordered_set<r_uint64>               m_futureIndexKeySet; // 期货指数 key 快速查找
        mutable std::mutex                         m_futureIndexKeySetMutex; // 保护 m_futureIndexKeySet (strand 线程读 / 主线程写)
        boost::signals2::scoped_connection         m_futurePriceConn;
        boost::signals2::scoped_connection         m_futureInstrumentsConn;
        boost::signals2::scoped_connection         m_securityDomainConn;
        bool                                       m_bFutureDomain;     // 当前是否期货域
    };
}

#endif
