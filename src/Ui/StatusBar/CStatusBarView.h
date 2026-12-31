/**
 *  @file    CStatusBarView.h
 *  @brief   状态栏 QML 视图 - 深色科技风
 *  @author  hxp
 *  @since   2023-08-29
 *
 *  重构说明（2026-12-21）：
 *    - 由 CStatusBarManager（QPainter 实现）重构为 CStatusBarView（QML 实现）
 *    - 继承 CQmlWidget，渲染逻辑由 StatusBarView.qml 接管
 *    - CStatusBarModel 暴露指数/自选股/消息/连接状态到 QML
 *    - 竖向轮播指数由 QML ListView + Timer 驱动
 *    - 横向滚动自选股由 QML PathView/ListView 驱动
 *    - 数据订阅逻辑（价格回调/连接状态/通知）保留在 CStatusBarModel 中
 */

#ifndef __TKC_UI_STATUSBAR_CSTATUSBARVIEW_H__
#define __TKC_UI_STATUSBAR_CSTATUSBARVIEW_H__

#include <Qml/BaseQml/CQmlWidget.h>
#include <Quote/tks_QuoteStructs_Def.h>
#include <UiResource/CThemeDef.h>
#include <Client/ClientManager/CClientManager.h>
#include <unordered_set>
#include <boost/signals2.hpp>

namespace tkc
{

    /************************************************************************/
    /* 数据结构                                                             */
    /************************************************************************/

    struct IndexItem
    {
        QString                m_qsName;
        QString                m_qsValue;
        QString                m_qsChange;      // 涨跌额
        QString                m_qsChangePct;
        tkb::EThemeColor       m_eColorID;      // 涨跌颜色ID
    };

    struct WatchItem
    {
        QString                m_qsName;
        QString                m_qsPrice;
        QString                m_qsChange;
        QString                m_qsChangePct;
        tkb::EThemeColor       m_eColorID;
    };

    enum ENotifSeverity : r_int32
    {
        NOTIF_SEVERITY_INFO  = 0,
        NOTIF_SEVERITY_WARN  = 1,
        NOTIF_SEVERITY_ERROR = 2,
    };

    // 行情连接状态（保持与 CQuoteConfigDialog 兼容）
    enum EQuoteConnState
    {
        QUOTE_OFFLINE = 0,
        QUOTE_PARTIAL = 1,
        QUOTE_ONLINE  = 2,
    };

    struct NotificationItem
    {
        QString     m_qsText;
        QDateTime   m_time;
        r_int32     m_nSeverity;
        r_int32     m_nCategory;
    };

    /************************************************************************/
    /* CStatusBarModel — 暴露状态栏数据到 QML                              */
    /************************************************************************/
    class DLL_TRANS_STATUSBAR CStatusBarModel : public QObject
    {
        Q_OBJECT

        Q_PROPERTY(QVariantList indices READ indices NOTIFY indicesChanged)
        Q_PROPERTY(QVariantList watchlist READ watchlist NOTIFY watchlistChanged)

        // 单个合约属性（不触发 watchlistChanged，滚动不中断）
        Q_PROPERTY(QStringList watchNames     READ watchNames     NOTIFY watchlistUpdated)
        Q_PROPERTY(QStringList watchPrices    READ watchPrices    NOTIFY watchlistUpdated)
        Q_PROPERTY(QStringList watchChanges   READ watchChanges   NOTIFY watchlistUpdated)
        Q_PROPERTY(QStringList watchChangePcts READ watchChangePcts NOTIFY watchlistUpdated)
        Q_PROPERTY(QStringList watchColors    READ watchColors    NOTIFY watchlistUpdated)
        Q_PROPERTY(QString      currentMessage READ currentMessage NOTIFY messageChanged)
        Q_PROPERTY(QString      messageCategory READ messageCategory NOTIFY messageChanged)
        Q_PROPERTY(QString      messageColor READ messageColor NOTIFY messageChanged)
        Q_PROPERTY(r_int32      unreadCount READ unreadCount NOTIFY unreadChanged)
        Q_PROPERTY(r_int32      quoteConnState READ quoteConnState NOTIFY connStateChanged)
        Q_PROPERTY(bool         tradeConnected READ tradeConnected NOTIFY connStateChanged)
        Q_PROPERTY(QString      clockText READ clockText NOTIFY clockChanged)

    public:
        explicit CStatusBarModel(QObject* pParent = nullptr);
        ~CStatusBarModel();

        // ── QML 属性 ──
        QVariantList indices() const;
        QVariantList watchlist() const;
        QStringList  watchNames() const;
        QStringList  watchPrices() const;
        QStringList  watchChanges() const;
        QStringList  watchChangePcts() const;
        QStringList  watchColors() const;
        QString      currentMessage() const;
        QString      messageCategory() const;
        QString      messageColor() const;
        r_int32      unreadCount() const;
        r_int32      quoteConnState() const;
        bool         tradeConnected() const;
        QString      clockText() const;

        // ── 外部接口（CMainWindow 调用） ──
        void addMessage(const QString& qsText, r_int32 nSeverity, r_int32 nCategory);
        void markAllRead();
        void clearMessages();
        void updateQuoteConnState();

        // ── QML 可调用 ──
        Q_INVOKABLE void onZoneClicked(r_int32 nZoneID);
        Q_INVOKABLE QVariantList allNotifications() const;
        Q_INVOKABLE void markNotificationsRead();
        Q_INVOKABLE void clearAllNotifications();

        /// 获取原始通知列表（供 CMessageDialog 使用）
        const QList<NotificationItem>& notifications() const { return m_vNotifications; }

        enum EZone
        {
            ZONE_TRADE = 0,
            ZONE_QUOTE,
            ZONE_MSG,
            ZONE_INDEX,
            ZONE_WATCH,
        };

    signals:
        void indicesChanged();
        void watchlistChanged();
        void watchlistUpdated();
        void messageChanged();
        void unreadChanged();
        void connStateChanged();
        void clockChanged();
        void zoneClicked(r_int32 nZoneID);
        void notificationsChanged();

    private:
        // 数据
        QList<IndexItem>                            m_vIndices;
        QList<WatchItem>                            m_vWatchlist;
        QList<NotificationItem>                     m_vNotifications;

        r_int32                                     m_nCurMsg;
        r_int32                                     m_nUnread;

        // 连接状态
        bool                                        m_bTradeConnected;
        r_int32                                     m_nQuoteConnState;  // 0=offline 1=partial 2=online

        // 指数 stock keys
        std::vector<r_uint64>                       m_vIndexKeys;
        boost::signals2::scoped_connection          m_indexPriceConn;
        boost::signals2::scoped_connection          m_watchlistChangedConn;
        boost::signals2::scoped_connection          m_watchlistPriceConn;

        // 期货指数
        QList<IndexItem>                            m_vStockIndices;
        QList<IndexItem>                            m_vFutureIndices;
        std::vector<r_uint64>                       m_vFutureIndexKeys;
        std::unordered_set<r_uint64>                m_futureIndexKeySet;
        mutable std::mutex                          m_futureIndexKeySetMutex;
        boost::signals2::scoped_connection          m_futurePriceConn;
        boost::signals2::scoped_connection          m_futureInstrumentsConn;
        boost::signals2::scoped_connection          m_securityDomainConn;
        bool                                        m_bFutureDomain;

        // 价格回调合流节流（固定周期，不自我关闭）
        bool                                        m_bPriceDirty;
        r_int32                                     m_nRefreshTimerID;

        // 时钟定时器
        r_int32                                     m_nClockTimerID;

        // 消息轮播定时器
        r_int32                                     m_nMsgTimerID;

        // 内部方法
        void refreshIndices();
        void refreshWatchlist();
        void refreshFutureIndices();
        void rebuildFutureIndexKeys();
        QString colorName(tkb::EThemeColor eColor) const;

        // timerEvent
        void timerEvent(QTimerEvent* e) override;
    };

    /************************************************************************/
    /* CStatusBarView — QML 状态栏宿主控件                                  */
    /************************************************************************/
    class DLL_TRANS_STATUSBAR CStatusBarView : public tkb::CQmlWidget
    {
        Q_OBJECT

    public:
        explicit CStatusBarView(QWidget* pParent = nullptr);
        virtual ~CStatusBarView();

        // 外部接口（与 CStatusBarManager 兼容）
        void addMessage(const QString& qsText, r_int32 nSeverity, r_int32 nCategory);
        void updateQuoteConnState();

    protected:
        QUrl qmlSource() const override;
        void registerContext(QQmlContext* ctx) override;

    private:
        CStatusBarModel*    m_pStatusModel;
    };

} // namespace tkc

#endif // __TKC_UI_STATUSBAR_CSTATUSBARVIEW_H__
