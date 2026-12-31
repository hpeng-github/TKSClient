/**
 *  @file    CHomeView.h
 *  @brief   首页 QML 视图 - 深色科技风
 *  @author  hxp
 *  @since   2026-12-21
 *
 *  重构说明（2026-12-21）：
 *    - 由 CHomeOverviewPage / CHomeWatchlistPage / CHomeNewsPage / CHomeQuickPage
 *      (QWidget 实现) 重构为 CHomeView (QML 实现)
 *    - 继承 CQmlWidget，渲染逻辑由 HomeView.qml 接管
 *    - CHomeModel 暴露市场指数卡片 / 自选股 / 资讯 / 快捷入口 / 板块统计到 QML
 *    - 数据订阅逻辑（CQuotePriceCenter / CWatchlistManager / CMarketStatsCollector 等）
 *      保留在 CHomeModel 中
 *    - 页面切换由 StackLayout 驱动，currentPage 属性控制
 */

#ifndef __TKC_UI_HOME_CHOMEVIEW_H__
#define __TKC_UI_HOME_CHOMEVIEW_H__

#include <Qml/BaseQml/CQmlWidget.h>
#include <Quote/tks_QuoteStructs_Def.h>
#include <UiResource/CThemeDef.h>
#include <Client/ClientManager/CClientManager.h>
#include <QtCore/QAbstractListModel>
#include <boost/signals2.hpp>

namespace tkc
{

    /************************************************************************/
    /* CHomeListModel — 通用行模型 (role 固定, 原地更新, 避免 QML 全量重建)   */
    /************************************************************************/
    class DLL_TRANS_HOMEPANEL CHomeListModel : public QAbstractListModel
    {
        Q_OBJECT
        Q_PROPERTY(int count READ count NOTIFY countChanged)

    public:
        explicit CHomeListModel(const QStringList& vRoles, QObject* pParent = nullptr);
        ~CHomeListModel() override;

        int count() const;

        int rowCount(const QModelIndex& parent = QModelIndex()) const override;
        QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
        QHash<int, QByteArray> roleNames() const override;

        /** 全量更新: 行数变化走模型 reset; 行数不变则按行比较, 仅对变化行发 dataChanged */
        void setRows(const QList<QVariantMap>& vRows);

    signals:
        void countChanged();

    private:
        QStringList                 m_vRoles;
        QList<QVariantMap>          m_vRows;
    };

    /************************************************************************/
    /* CHomeModel — 暴露首页数据到 QML                                      */
    /************************************************************************/
    class DLL_TRANS_HOMEPANEL CHomeModel : public QObject
    {
        Q_OBJECT

        Q_PROPERTY(r_int32 currentPage READ currentPage WRITE setCurrentPage NOTIFY currentPageChanged)
        Q_PROPERTY(r_int32 marketType READ marketType NOTIFY marketTypeChanged)
        Q_PROPERTY(CHomeListModel* overviewCards READ overviewCards CONSTANT)
        Q_PROPERTY(CHomeListModel* segmentStats READ segmentStats CONSTANT)
        Q_PROPERTY(CHomeListModel* distStats READ distStats CONSTANT)
        Q_PROPERTY(CHomeListModel* watchlist READ watchlist CONSTANT)
        Q_PROPERTY(QVariantList newsItems READ newsItems NOTIFY newsItemsChanged)
        Q_PROPERTY(QVariantList quickActions READ quickActions NOTIFY quickActionsChanged)

    public:
        explicit CHomeModel(QObject* pParent = nullptr);
        ~CHomeModel();

        // ── QML 属性 ──
        r_int32      currentPage() const;
        void         setCurrentPage(r_int32 nPage);

        r_int32      marketType() const;

        CHomeListModel* overviewCards() const;
        CHomeListModel* segmentStats() const;
        CHomeListModel* distStats() const;
        CHomeListModel* watchlist() const;
        QVariantList newsItems() const;
        QVariantList quickActions() const;

        // ── 外部接口（CHomePanelManager / CHomeView 调用） ──
        void setCurrentPageIndex(r_int32 nIndex);

        /// 视图可见性变化（show/hide）：不可见时暂停定时刷新与信号发射
        void setActive(bool bActive);

        // ── QML 可调用 ──
        Q_INVOKABLE void onMarketTypeClicked(r_int32 nType);
        Q_INVOKABLE void onCardClicked(r_int32 nIndex);
        Q_INVOKABLE void onActionClicked(r_int32 nIndex);
        Q_INVOKABLE void onWatchlistItemClicked(r_int32 nIndex);
        Q_INVOKABLE void onNewsItemClicked(r_int32 nIndex);
        Q_INVOKABLE void onSegmentCellClicked(r_int32 nRow, r_int32 nCol);
        Q_INVOKABLE void onDistCellClicked(r_int32 nSeg, r_int32 nBucket);

    signals:
        void currentPageChanged();
        void marketTypeChanged();
        void newsItemsChanged();
        void quickActionsChanged();
        void pageSwitchRequested(r_int32 nPage);

    private:
        // 当前页面 (0=overview, 1=watchlist, 2=news, 3=quick)
        r_int32                 m_nCurrentPage;

        // 市场类型 (0=stock, 1=future, 2=option)
        r_int32                 m_nMarketType;

        // ── 行模型 (QML 绑定, 原地更新) ──
        CHomeListModel*         m_pOverviewModel;
        CHomeListModel*         m_pSegmentModel;
        CHomeListModel*         m_pDistModel;
        CHomeListModel*         m_pWatchlistModel;

        // ── 指数卡片数据 ──
        struct IndexCardData
        {
            QString qsName;
            QString qsValue;
            QString qsChange;
            QString qsChangePct;
            QString qsColorName;  // "CLR_Price_Up" / "CLR_Price_Down" / ""
        };
        QList<IndexCardData>    m_vOverviewCards;

        // ── 指数定义 ──
        struct IndexDef
        {
            QString exchange;
            QString code;
            QString name;
            double  basePrice;  // 假数据模式 (>0 启用)
        };
        QList<IndexDef>         m_vIndexDefs;

        // 指数 stock keys (用于价格订阅)
        std::vector<r_uint64>   m_vIndexKeys;

        // ── 板块统计数据 ──
        struct SegStatData
        {
            QString qsName;
            r_int32 nUp;
            r_int32 nDown;
            r_int32 nFlat;
            r_int32 nLimitUp;
            r_int32 nLimitDown;
            double  dAmount;
            double  dVolume;
        };
        QList<SegStatData>      m_vSegmentStats;

        // ── 涨跌幅分布数据 ──
        struct DistStatData
        {
            QString qsName;
            QList<r_int32> vDist;  // 11 buckets
        };
        QList<DistStatData>     m_vDistStats;

        // ── 自选股数据 ──
        struct WatchlistData
        {
            QString qsCode;
            QString qsName;
            QString qsPrice;
            QString qsChangePct;
            QString qsVolume;
            QString qsColorName;
        };
        QList<WatchlistData>    m_vWatchlist;

        // ── 资讯数据 (静态) ──
        struct NewsData
        {
            QString qsTime;
            QString qsSource;
            QString qsTitle;
            QString qsCategory;
        };
        QList<NewsData>         m_vNewsItems;

        // ── 快捷入口数据 (静态) ──
        struct QuickActionData
        {
            QString qsName;
            QString qsDesc;
            QString qsShortcut;
        };
        QList<QuickActionData>  m_vQuickActions;

        // ── 期货主力合约品种定义 ──
        struct FutureIndexDef
        {
            QString exchange;
            QString prefix;
            QString name;
        };
        QList<FutureIndexDef>   m_vFutureIdxDefs;

        // 期货板块名称
        QStringList             m_vFutureSegNames;

        // ── 价格订阅连接 ──
        boost::signals2::scoped_connection m_watchlistChangedConn;
        boost::signals2::scoped_connection m_watchlistPriceConn;
        boost::signals2::scoped_connection m_securityDomainConn;

        // 价格回调脏标记节流
        bool                    m_bPriceDirty;
        r_int32                 m_nRefreshTimerID;

        // 刷新定时器 (3s, 对应原 CHomeOverviewPage 的 m_pTimer)
        r_int32                 m_nOverviewTimerID;

        // 视图当前是否可见 (不可见时停止定时器, 避免后台刷新拖累其它界面)
        bool                    m_bActive;

        // ── 内部方法 ──
        void buildStockIndices();
        void buildFutureIndices();
        void buildOptionIndices();
        void buildStaticData();
        void refreshOverview();
        void refreshWatchlist();
        void refreshSegmentStats();
        void refreshForCurrentPage();
        void syncOverviewModel();
        void syncSegmentModels();
        void syncWatchlistModel();
        void onPriceRefreshTick();
        void ensureRefreshTimer();
        QString colorNameForChange(double dUpDown) const;
        QString formatPrice(double dValue, r_int32 nPrecision = 2) const;
        QString formatChange(double dValue, r_int32 nPrecision = 2) const;
        QString formatChangePct(double dValue) const;
        QString formatVolume(double dValue) const;

        // timerEvent
        void timerEvent(QTimerEvent* e) override;
    };

    /************************************************************************/
    /* CHomeView — QML 首页宿主控件                                         */
    /************************************************************************/
    class DLL_TRANS_HOMEPANEL CHomeView : public tkb::CQmlWidget
    {
        Q_OBJECT

    public:
        explicit CHomeView(QWidget* pParent = nullptr);
        virtual ~CHomeView();

        /** 设置当前页面索引 (0=overview, 1=watchlist, 2=news, 3=quick) */
        void setCurrentPageIndex(r_int32 nIndex);

    protected:
        QUrl qmlSource() const override;
        void registerContext(QQmlContext* ctx) override;
        void showEvent(QShowEvent* e) override;
        void hideEvent(QHideEvent* e) override;

    private:
        CHomeModel*     m_pHomeModel;
    };

} // namespace tkc

#endif // __TKC_UI_HOME_CHOMEVIEW_H__
