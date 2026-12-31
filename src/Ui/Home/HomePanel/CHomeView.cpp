/**
 *  @file    CHomeView.cpp
 *  @brief   首页 QML 视图实现 - 深色科技风
 *  @author  hxp
 *  @since   2026-12-21
 *
 *  重构说明（2026-12-21）：
 *    - 由 QWidget 自绘改为 QML 声明式渲染
 *    - 数据订阅（指数/自选股/板块统计/期货）保留在 CHomeModel 中
 *    - 页面切换由 QML StackLayout + homeModel.currentPage 驱动
 *    - 点击事件由 QML → homeModel.onXxxClicked → pageSwitchRequested
 */

#include "CHomeView.h"
#include "CStockFilterPopup.h"
#include <DataCenter/CQuotePriceCenter.h>
#include <DataCenter/CWatchlistManager.h>
#include <DataCenter/CInstrumentCenter.h>
#include <DataCenter/CMarketStatsCollector.h>
#include <DataCenter/CFutureStatsCollector.h>
#include <Quote/tks_QuoteStructs.h>
#include <quoter/QuoteMeta.h>
#include <quoter/SecurityCategory.h>
#include <UiResource/CThemeManager.h>
#include <UiEvent/eventDef.h>
#include <QtCore/qpointer.h>
#include <QtCore/qdatetime.h>
#include <QtCore/qrandom.h>
#include <QtGui/QCursor>
#include <QtGui/QShowEvent>
#include <QtGui/QHideEvent>
#include <cmath>

using namespace tkb;

namespace tkc
{
    /************************************************************************/
    /* 静态数据                                                             */
    /************************************************************************/

    // 股票指数定义
    static const struct { const char* exchange; const char* code; const char* name; } s_stockIndices[] = {
        { "SH", "000001", "上证指数" },
        { "SZ", "399001", "深证成指" },
        { "SZ", "399006", "创业板指" },
        { "SH", "000688", "科创50"  },
        { "SH", "000300", "沪深300" },
    };
    static const r_int32 s_nStockIndexCount = sizeof(s_stockIndices) / sizeof(s_stockIndices[0]);

    // 期货主力合约品种定义 (交易所, 品种前缀, 显示名)
    static const struct { const char* exchange; const char* prefix; const char* name; } s_futureIdxDefs[] = {
        { "IF", "IF", "沪深300期货" },
        { "IF", "IH", "上证50期货"  },
        { "SF", "CU", "沪铜主力"    },
        { "SF", "RB", "螺纹钢主力"  },
        { "DF", "I",  "铁矿石主力"  },
        { "INE","SC", "原油主力"    },
    };
    static const r_int32 s_nFutureIdxDefCount = sizeof(s_futureIdxDefs) / sizeof(s_futureIdxDefs[0]);

    // 期货指数假数据 (期权模式)
    static const struct { const char* exchange; const char* code; const char* name; double basePrice; } s_futureFakeIndices[] = {
        { "IF", "IF主力",  "沪深300期货", 3850.0 },
        { "IF", "IH主力",  "上证50期货",  2580.0 },
        { "SF", "CU主力",  "沪铜主力",    68500.0 },
        { "SF", "RB主力",  "螺纹钢主力",  3685.0 },
        { "DF", "I主力",   "铁矿石主力",  865.0 },
        { "INE","SC主力",  "原油主力",    625.0 },
    };
    static const r_int32 s_nFutureFakeCount = sizeof(s_futureFakeIndices) / sizeof(s_futureFakeIndices[0]);

    // 期货板块名称
    static const QStringList s_futureSegNames = {
        QStringLiteral("全市场"), QStringLiteral("中金所"), QStringLiteral("上期所"),
        QStringLiteral("大商所"), QStringLiteral("郑商所"), QStringLiteral("能源中心"),
        QStringLiteral("广期所"), QStringLiteral("自选"),
    };

    /************************************************************************/
    /* class CHomeListModel                                                 */
    /************************************************************************/
    CHomeListModel::CHomeListModel(const QStringList& vRoles, QObject* pParent)
        : QAbstractListModel(pParent)
        , m_vRoles(vRoles)
    {
    }

    CHomeListModel::~CHomeListModel()
    {
    }

    int CHomeListModel::count() const
    {
        return m_vRows.size();
    }

    int CHomeListModel::rowCount(const QModelIndex& parent) const
    {
        if (parent.isValid())
            return 0;
        return m_vRows.size();
    }

    QVariant CHomeListModel::data(const QModelIndex& index, int role) const
    {
        if (!index.isValid() || index.row() < 0 || index.row() >= m_vRows.size())
            return QVariant();
        r_int32 nCol = role - Qt::UserRole;
        if (nCol < 0 || nCol >= m_vRoles.size())
            return QVariant();
        return m_vRows[index.row()].value(m_vRoles[nCol]);
    }

    QHash<int, QByteArray> CHomeListModel::roleNames() const
    {
        QHash<int, QByteArray> hNames;
        for (r_int32 i = 0; i < m_vRoles.size(); ++i)
            hNames.insert(Qt::UserRole + i, m_vRoles[i].toUtf8());
        return hNames;
    }

    void CHomeListModel::setRows(const QList<QVariantMap>& vRows)
    {
        // 行数变化 (切市场/自选增删): 走标准 reset, QML 重建委托
        if (vRows.size() != m_vRows.size())
        {
            beginResetModel();
            m_vRows = vRows;
            endResetModel();
            emit countChanged();
            return;
        }

        // 行数不变: 按行比较, 只对变化的行发 dataChanged, 委托原地更新
        for (r_int32 i = 0; i < vRows.size(); ++i)
        {
            if (vRows[i] == m_vRows[i])
                continue;
            m_vRows[i] = vRows[i];
            QModelIndex idx = index(i, 0);
            emit dataChanged(idx, idx);
        }
    }

    /************************************************************************/
    /* class CHomeModel                                                     */
    /************************************************************************/
    CHomeModel::CHomeModel(QObject* pParent)
        : QObject(pParent)
        , m_nCurrentPage(0)
        , m_nMarketType(0)
        , m_pOverviewModel(nullptr)
        , m_pSegmentModel(nullptr)
        , m_pDistModel(nullptr)
        , m_pWatchlistModel(nullptr)
        , m_bPriceDirty(false)
        , m_nRefreshTimerID(-1)
        , m_nOverviewTimerID(-1)
        , m_bActive(false)
    {
        // ── 行模型 (role 名与 QML 委托绑定一致) ──
        m_pOverviewModel = new CHomeListModel(QStringList{
            QStringLiteral("name"), QStringLiteral("value"), QStringLiteral("change"),
            QStringLiteral("changePct"), QStringLiteral("colorName") }, this);
        m_pSegmentModel = new CHomeListModel(QStringList{
            QStringLiteral("name"), QStringLiteral("up"), QStringLiteral("down"),
            QStringLiteral("flat"), QStringLiteral("limitUp"), QStringLiteral("limitDown"),
            QStringLiteral("amount"), QStringLiteral("volume") }, this);
        m_pDistModel = new CHomeListModel(QStringList{
            QStringLiteral("name"), QStringLiteral("dist") }, this);
        m_pWatchlistModel = new CHomeListModel(QStringList{
            QStringLiteral("code"), QStringLiteral("name"), QStringLiteral("price"),
            QStringLiteral("changePct"), QStringLiteral("volume"), QStringLiteral("colorName") }, this);

        // 构建静态数据 (资讯/快捷入口)
        buildStaticData();

        // 构建股票指数定义
        buildStockIndices();

        // 初始填充指数卡片 (价格待实时更新)
        m_vOverviewCards.clear();
        for (r_int32 i = 0; i < m_vIndexDefs.size(); ++i)
        {
            m_vOverviewCards.append(IndexCardData{
                m_vIndexDefs[i].name,
                QStringLiteral("--"),
                QStringLiteral("--"),
                QStringLiteral("--"),
                QString()
            });
        }
        syncOverviewModel();

        // ── 初始刷新指数数据 (后续由 3s 定时器刷新, 与原 CHomeOverviewPage 一致) ──
        refreshOverview();

        // ── 订阅自选股列表变更 + 实时价格 ──
        refreshWatchlist();
        m_watchlistChangedConn = tkd::CWatchlistManager::instance()->connectChanged([this]() {
                QPointer<CHomeModel> pThis(this);
                QMetaObject::invokeMethod(this, [pThis]() {
                    if (!pThis) return;
                    pThis->refreshWatchlist();
                    pThis->m_watchlistPriceConn = tkd::CQuotePriceCenter::instance()->connectPriceChanged(
                        tkd::CWatchlistManager::instance()->getWatchlist(),
                        [pThis](const std::vector<tks::CStockInstrumentPricePtr>&) {
                            QPointer<CHomeModel> pInner(pThis);
                            QMetaObject::invokeMethod(pThis, [pInner]() {
                                if (!pInner) return;
                                pInner->m_bPriceDirty = true;
                                pInner->ensureRefreshTimer();
                            }, Qt::QueuedConnection);
                        });
                }, Qt::QueuedConnection);
            });

        // 订阅自选股价格 (初始)
        m_watchlistPriceConn = tkd::CQuotePriceCenter::instance()->connectPriceChanged(
            tkd::CWatchlistManager::instance()->getWatchlist(),
            [this](const std::vector<tks::CStockInstrumentPricePtr>&) {
                QPointer<CHomeModel> pThis(this);
                QMetaObject::invokeMethod(this, [pThis]() {
                    if (!pThis) return;
                    pThis->m_bPriceDirty = true;
                    pThis->ensureRefreshTimer();
                }, Qt::QueuedConnection);
            });

        // ── 订阅全局市场类型变更 ──
        m_securityDomainConn = tksc::CClientManager::instance()->connectSecurityDomainChanged([this]() {
                QPointer<CHomeModel> pThis(this);
                QMetaObject::invokeMethod(this, [pThis]() {
                    if (!pThis) return;
                    tkq::ESecurityDomain eType = tksc::CClientManager::instance()->getSecurityDomain();
                    switch (eType)
                    {
                    case tkq::TKSD_EQUITY:
                        pThis->m_nMarketType = 0;
                        pThis->buildStockIndices();
                        break;
                    case tkq::TKSD_FUTURE:
                        pThis->m_nMarketType = 1;
                        pThis->buildFutureIndices();
                        break;
                    case tkq::TKSD_OPTION:
                        pThis->m_nMarketType = 2;
                        pThis->buildOptionIndices();
                        break;
                    }
                    emit pThis->marketTypeChanged();
                    pThis->refreshForCurrentPage();
                }, Qt::QueuedConnection);
            });

        // ── 概览页 3s 定时刷新 (板块统计) ──
        // 定时器在 setActive(true) (showEvent) 时才启动, 隐藏时暂停
        // 初始刷新板块统计 (准备首屏数据, 不启动定时器)
        refreshSegmentStats();
    }

    CHomeModel::~CHomeModel()
    {
        if (m_nRefreshTimerID >= 0)
            killTimer(m_nRefreshTimerID);
        if (m_nOverviewTimerID >= 0)
            killTimer(m_nOverviewTimerID);
    }

    /************************************************************************/
    /* QML 属性                                                             */
    /************************************************************************/
    r_int32 CHomeModel::currentPage() const { return m_nCurrentPage; }

    void CHomeModel::setCurrentPage(r_int32 nPage)
    {
        if (m_nCurrentPage == nPage)
            return;
        m_nCurrentPage = nPage;
        emit currentPageChanged();
        // 切页时立即刷新当前页数据 (此前隐藏页不刷新)
        refreshForCurrentPage();
    }

    r_int32 CHomeModel::marketType() const { return m_nMarketType; }

    CHomeListModel* CHomeModel::overviewCards() const { return m_pOverviewModel; }
    CHomeListModel* CHomeModel::segmentStats() const { return m_pSegmentModel; }
    CHomeListModel* CHomeModel::distStats() const { return m_pDistModel; }
    CHomeListModel* CHomeModel::watchlist() const { return m_pWatchlistModel; }

    void CHomeModel::syncOverviewModel()
    {
        QList<QVariantMap> vRows;
        for (r_int32 i = 0; i < m_vOverviewCards.size(); ++i)
        {
            const IndexCardData& card = m_vOverviewCards[i];
            vRows.append(QVariantMap{
                { QStringLiteral("name"),      card.qsName },
                { QStringLiteral("value"),     card.qsValue },
                { QStringLiteral("change"),    card.qsChange },
                { QStringLiteral("changePct"), card.qsChangePct },
                { QStringLiteral("colorName"), card.qsColorName },
            });
        }
        m_pOverviewModel->setRows(vRows);
    }

    void CHomeModel::syncSegmentModels()
    {
        QList<QVariantMap> vSegRows;
        for (r_int32 i = 0; i < m_vSegmentStats.size(); ++i)
        {
            const SegStatData& seg = m_vSegmentStats[i];
            vSegRows.append(QVariantMap{
                { QStringLiteral("name"),      seg.qsName },
                { QStringLiteral("up"),        seg.nUp },
                { QStringLiteral("down"),      seg.nDown },
                { QStringLiteral("flat"),      seg.nFlat },
                { QStringLiteral("limitUp"),   seg.nLimitUp },
                { QStringLiteral("limitDown"), seg.nLimitDown },
                { QStringLiteral("amount"),    seg.dAmount },
                { QStringLiteral("volume"),    seg.dVolume },
            });
        }
        m_pSegmentModel->setRows(vSegRows);

        QList<QVariantMap> vDistRows;
        for (r_int32 i = 0; i < m_vDistStats.size(); ++i)
        {
            const DistStatData& dist = m_vDistStats[i];
            QVariantList vDist;
            for (r_int32 j = 0; j < dist.vDist.size(); ++j)
                vDist.append(dist.vDist[j]);
            vDistRows.append(QVariantMap{
                { QStringLiteral("name"), dist.qsName },
                { QStringLiteral("dist"), vDist },
            });
        }
        m_pDistModel->setRows(vDistRows);
    }

    void CHomeModel::syncWatchlistModel()
    {
        QList<QVariantMap> vRows;
        for (r_int32 i = 0; i < m_vWatchlist.size(); ++i)
        {
            const WatchlistData& item = m_vWatchlist[i];
            vRows.append(QVariantMap{
                { QStringLiteral("code"),      item.qsCode },
                { QStringLiteral("name"),      item.qsName },
                { QStringLiteral("price"),     item.qsPrice },
                { QStringLiteral("changePct"), item.qsChangePct },
                { QStringLiteral("volume"),    item.qsVolume },
                { QStringLiteral("colorName"), item.qsColorName },
            });
        }
        m_pWatchlistModel->setRows(vRows);
    }

    QVariantList CHomeModel::newsItems() const
    {
        QVariantList vList;
        for (r_int32 i = 0; i < m_vNewsItems.size(); ++i)
        {
            const NewsData& item = m_vNewsItems[i];
            vList.append(QVariantMap{
                { QStringLiteral("time"),     item.qsTime },
                { QStringLiteral("source"),   item.qsSource },
                { QStringLiteral("title"),    item.qsTitle },
                { QStringLiteral("category"), item.qsCategory },
            });
        }
        return vList;
    }

    QVariantList CHomeModel::quickActions() const
    {
        QVariantList vList;
        for (r_int32 i = 0; i < m_vQuickActions.size(); ++i)
        {
            const QuickActionData& item = m_vQuickActions[i];
            vList.append(QVariantMap{
                { QStringLiteral("name"),     item.qsName },
                { QStringLiteral("desc"),     item.qsDesc },
                { QStringLiteral("shortcut"), item.qsShortcut },
            });
        }
        return vList;
    }

    /************************************************************************/
    /* 外部接口                                                             */
    /************************************************************************/
    void CHomeModel::setCurrentPageIndex(r_int32 nIndex)
    {
        setCurrentPage(nIndex);
    }

    void CHomeModel::setActive(bool bActive)
    {
        if (m_bActive == bActive)
            return;
        m_bActive = bActive;

        if (m_bActive)
        {
            // 恢复可见: 启动 3s 概览定时器并立即补一次刷新
            if (m_nOverviewTimerID < 0)
                m_nOverviewTimerID = startTimer(3000);
            if (m_bPriceDirty)
                ensureRefreshTimer();
            refreshForCurrentPage();
        }
        else
        {
            // 隐藏: 停掉所有定时刷新, 不再产生后台重绘
            if (m_nOverviewTimerID >= 0)
            {
                killTimer(m_nOverviewTimerID);
                m_nOverviewTimerID = -1;
            }
            if (m_nRefreshTimerID >= 0)
            {
                killTimer(m_nRefreshTimerID);
                m_nRefreshTimerID = -1;
            }
            m_bPriceDirty = false;
        }
    }

    // 只刷新当前可见页面所需的数据, 隐藏页不 emit
    void CHomeModel::refreshForCurrentPage()
    {
        if (!m_bActive)
            return;
        switch (m_nCurrentPage)
        {
        case 0:
            refreshOverview();
            refreshSegmentStats();
            break;
        case 1:
            refreshWatchlist();
            break;
        default:
            break;
        }
    }

    /************************************************************************/
    /* Q_INVOKABLE 回调                                                     */
    /************************************************************************/
    void CHomeModel::onMarketTypeClicked(r_int32 nType)
    {
        tkq::ESecurityDomain eDomain;
        switch (nType)
        {
        case 0: eDomain = tkq::TKSD_EQUITY;  break;
        case 1: eDomain = tkq::TKSD_FUTURE;  break;
        case 2: eDomain = tkq::TKSD_OPTION;  break;
        default: return;
        }
        tksc::CClientManager::instance()->setSecurityDomain(eDomain);
    }

    void CHomeModel::onCardClicked(r_int32 nIndex)
    {
        (void)nIndex;
        // 可扩展: 跳转到行情详情
    }

    void CHomeModel::onActionClicked(r_int32 nIndex)
    {
        // 快捷入口点击 → 切换到对应面板
        // 0=行情中心, 1=交易终端, 2=策略管理, 3=工具箱
        switch (nIndex)
        {
        case 0: emit pageSwitchRequested(-1); break;  // 行情 (由上层解析)
        case 1: emit pageSwitchRequested(-2); break;  // 交易
        case 2: emit pageSwitchRequested(-3); break;  // 策略
        case 3: emit pageSwitchRequested(-4); break;  // 工具
        default: break;
        }
    }

    void CHomeModel::onWatchlistItemClicked(r_int32 nIndex)
    {
        (void)nIndex;
        // 可扩展: 跳转到行情详情
    }

    void CHomeModel::onNewsItemClicked(r_int32 nIndex)
    {
        (void)nIndex;
        // 可扩展: 打开资讯详情
    }

    void CHomeModel::onSegmentCellClicked(r_int32 nRow, r_int32 nCol)
    {
        // 列映射: 1=上涨(0), 2=下跌(1), 3=平盘(2), 4=涨停(3), 5=跌停(4)
        if (nCol < 1 || nCol > 5)
            return;

        StockFilterCriteria criteria;
        criteria.nSegmentIndex = nRow;
        criteria.nStatus = nCol - 1;
        criteria.nBucket = -1;
        criteria.eDomain = tkq::TKSD_EQUITY;

        QPoint globalPos = QCursor::pos();
        CStockFilterPopup* pPopup = new CStockFilterPopup(criteria, globalPos, nullptr);
        pPopup->show();
    }

    void CHomeModel::onDistCellClicked(r_int32 nSeg, r_int32 nBucket)
    {
        if (nBucket < 0 || nBucket >= 11)
            return;

        StockFilterCriteria criteria;
        criteria.nSegmentIndex = nSeg;
        criteria.nBucket = nBucket;
        criteria.nStatus = -1;
        criteria.eDomain = tkq::TKSD_EQUITY;

        QPoint globalPos = QCursor::pos();
        CStockFilterPopup* pPopup = new CStockFilterPopup(criteria, globalPos, nullptr);
        pPopup->show();
    }

    /************************************************************************/
    /* 内部方法                                                             */
    /************************************************************************/
    void CHomeModel::buildStockIndices()
    {
        m_vIndexDefs.clear();
        m_vIndexKeys.clear();

        for (r_int32 i = 0; i < s_nStockIndexCount; ++i)
        {
            m_vIndexDefs.append(IndexDef{
                QString::fromLatin1(s_stockIndices[i].exchange),
                QString::fromLatin1(s_stockIndices[i].code),
                QString::fromUtf8(s_stockIndices[i].name),
                0.0
            });
        }

        // 构建 stock keys 用于价格订阅 (exchange + code 组合 hash)
        for (r_int32 i = 0; i < m_vIndexDefs.size(); ++i)
        {
            std::string strMarket = m_vIndexDefs[i].exchange.toStdString();
            std::string strCode = m_vIndexDefs[i].code.toStdString();
            m_vIndexKeys.push_back(tku::hash(strMarket + strCode));
        }

        // 重置 overview cards
        m_vOverviewCards.clear();
        for (r_int32 i = 0; i < m_vIndexDefs.size(); ++i)
        {
            m_vOverviewCards.append(IndexCardData{
                m_vIndexDefs[i].name,
                QStringLiteral("--"),
                QStringLiteral("--"),
                QStringLiteral("--"),
                QString()
            });
        }
        syncOverviewModel();
    }

    void CHomeModel::buildFutureIndices()
    {
        m_vIndexDefs.clear();
        m_vIndexKeys.clear();

        // 从合约中心查找主力合约
        boost::shared_ptr<const std::unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr> > pFutures =
            tkd::CInstrumentCenter::instance()->getFutureInstruments();
        if (pFutures && !pFutures->empty())
        {
            // 品种前缀 → 主力合约信息
            std::unordered_map<std::string, IndexDef> found;

            for (const std::pair<const r_uint64, tks::CFutureInstrumentDetailPtr>& pair : *pFutures)
            {
                const tks::CFutureInstrumentDetailPtr& pDetail = pair.second;
                if (!pDetail || pDetail->m_nMainContract != 1)
                    continue;

                std::string strExch = pDetail->m_stock.m_strExchangeID;
                std::string strCode = pDetail->m_stock.m_strInstrumentID;

                for (r_int32 i = 0; i < s_nFutureIdxDefCount; ++i)
                {
                    std::string sPrefix = s_futureIdxDefs[i].prefix;
                    std::string sExch = s_futureIdxDefs[i].exchange;
                    if (strExch != sExch)
                        continue;
                    if (strCode.size() <= sPrefix.size() || strCode.substr(0, sPrefix.size()) != sPrefix)
                        continue;
                    if (strCode[sPrefix.size()] < '0' || strCode[sPrefix.size()] > '9')
                        continue;

                    std::string key = sExch + "_" + sPrefix;
                    if (found.find(key) == found.end())
                    {
                        found[key] = IndexDef{
                            QString::fromLatin1(sExch.c_str()),
                            QString::fromLatin1(strCode.c_str()),
                            QString::fromUtf8(s_futureIdxDefs[i].name),
                            0.0
                        };
                    }
                    break;
                }
            }

            for (r_int32 i = 0; i < s_nFutureIdxDefCount; ++i)
            {
                std::string key = std::string(s_futureIdxDefs[i].exchange) + "_" + s_futureIdxDefs[i].prefix;
                std::unordered_map<std::string, IndexDef>::iterator it = found.find(key);
                if (it != found.end())
                    m_vIndexDefs.append(it->second);
            }
        }

        // 构建 future keys
        for (r_int32 i = 0; i < m_vIndexDefs.size(); ++i)
        {
            m_vIndexKeys.push_back(tku::hash(
                (m_vIndexDefs[i].exchange.toStdString() + m_vIndexDefs[i].code.toStdString()).c_str()));
        }

        // 重置 overview cards
        m_vOverviewCards.clear();
        for (r_int32 i = 0; i < m_vIndexDefs.size(); ++i)
        {
            m_vOverviewCards.append(IndexCardData{
                m_vIndexDefs[i].name,
                QStringLiteral("--"),
                QStringLiteral("--"),
                QStringLiteral("--"),
                QString()
            });
        }
        syncOverviewModel();
    }

    void CHomeModel::buildOptionIndices()
    {
        m_vIndexDefs.clear();
        m_vIndexKeys.clear();

        // 期权使用假数据模式 (复用期货指数)
        for (r_int32 i = 0; i < s_nFutureFakeCount; ++i)
        {
            m_vIndexDefs.append(IndexDef{
                QString::fromLatin1(s_futureFakeIndices[i].exchange),
                QString::fromLatin1(s_futureFakeIndices[i].code),
                QString::fromUtf8(s_futureFakeIndices[i].name),
                s_futureFakeIndices[i].basePrice
            });
        }

        // 假数据模式不需要 stock keys, 但保持 keys 为空
        // 重置 overview cards
        m_vOverviewCards.clear();
        for (r_int32 i = 0; i < m_vIndexDefs.size(); ++i)
        {
            m_vOverviewCards.append(IndexCardData{
                m_vIndexDefs[i].name,
                QStringLiteral("--"),
                QStringLiteral("--"),
                QStringLiteral("--"),
                QString()
            });
        }
        syncOverviewModel();
    }

    void CHomeModel::buildStaticData()
    {
        // 资讯 (静态数据, 与原 CHomeNewsPage 一致)
        m_vNewsItems.clear();
        m_vNewsItems.append(NewsData{ QStringLiteral("10:30"), QStringLiteral("财经网"),   QStringLiteral("央行下调存款准备金率0.25个百分点"),       QStringLiteral("宏观") });
        m_vNewsItems.append(NewsData{ QStringLiteral("09:45"), QStringLiteral("证券报"),   QStringLiteral("三季报披露完毕 超六成公司盈利增长"),       QStringLiteral("市场") });
        m_vNewsItems.append(NewsData{ QStringLiteral("09:15"), QStringLiteral("新华财经"), QStringLiteral("新能源板块持续走强 多股涨停"),             QStringLiteral("板块") });
        emit newsItemsChanged();

        // 快捷入口 (静态数据, 与原 CHomeQuickPage 一致)
        m_vQuickActions.clear();
        m_vQuickActions.append(QuickActionData{ QStringLiteral("行情中心"), QStringLiteral("查看实时行情"), QStringLiteral("Ctrl+Q") });
        m_vQuickActions.append(QuickActionData{ QStringLiteral("交易终端"), QStringLiteral("下单交易"),     QStringLiteral("Ctrl+T") });
        m_vQuickActions.append(QuickActionData{ QStringLiteral("策略管理"), QStringLiteral("查看运行策略"), QStringLiteral("Ctrl+S") });
        m_vQuickActions.append(QuickActionData{ QStringLiteral("工具箱"),   QStringLiteral("回测/选股等"),   QStringLiteral("Ctrl+L") });
        emit quickActionsChanged();
    }

    void CHomeModel::refreshOverview()
    {
        if (m_nMarketType == 2)
        {
            // 假数据模式 (期权): 基于基础价格生成随机波动
            QRandomGenerator rng(QTime::currentTime().msec());
            for (r_int32 i = 0; i < m_vIndexDefs.size(); ++i)
            {
                double dBase = m_vIndexDefs[i].basePrice;
                if (dBase <= 0)
                {
                    m_vOverviewCards[i].qsValue     = QStringLiteral("--");
                    m_vOverviewCards[i].qsChange    = QStringLiteral("--");
                    m_vOverviewCards[i].qsChangePct = QStringLiteral("--");
                    m_vOverviewCards[i].qsColorName = QString();
                    continue;
                }
                double dRate = (rng.bounded(200) - 100) / 100.0;  // -1.00 ~ +1.00
                double dLastPrice = dBase * (1.0 + dRate / 100.0);
                double dUpDown = dLastPrice - dBase;

                m_vOverviewCards[i].qsValue     = formatPrice(dLastPrice, 2);
                m_vOverviewCards[i].qsChange    = formatChange(dUpDown, 2);
                m_vOverviewCards[i].qsChangePct = formatChangePct(dRate);
                m_vOverviewCards[i].qsColorName = colorNameForChange(dUpDown);
            }
            syncOverviewModel();
            return;
        }

        if (m_nMarketType == 1)
        {
            // 期货模式: 用 getFuturePrice 取真实期货价格
            for (r_int32 i = 0; i < m_vIndexDefs.size(); ++i)
            {
                tks::CFutureInstrumentPricePtr pPrice = tkd::CQuotePriceCenter::instance()->getFuturePrice(
                    m_vIndexDefs[i].exchange.toStdString(),
                    m_vIndexDefs[i].code.toStdString());
                if (pPrice && pPrice->m_dLastPrice > 0)
                {
                    m_vOverviewCards[i].qsValue     = formatPrice(pPrice->m_dLastPrice, 2);
                    m_vOverviewCards[i].qsChange    = formatChange(pPrice->m_dUpDown, 2);
                    m_vOverviewCards[i].qsChangePct = formatChangePct(pPrice->m_dUpDownRate);
                    m_vOverviewCards[i].qsColorName = colorNameForChange(pPrice->m_dUpDown);
                }
                else
                {
                    m_vOverviewCards[i].qsValue     = QStringLiteral("--");
                    m_vOverviewCards[i].qsChange    = QStringLiteral("--");
                    m_vOverviewCards[i].qsChangePct = QStringLiteral("--");
                    m_vOverviewCards[i].qsColorName = QString();
                }
            }
            syncOverviewModel();
            return;
        }

        // 股票模式: 用 getPrice 取真实股票价格
        for (r_int32 i = 0; i < m_vIndexDefs.size(); ++i)
        {
            tks::CStockInstrumentPricePtr pPrice = tkd::CQuotePriceCenter::instance()->getPrice(
                m_vIndexDefs[i].exchange.toStdString(),
                m_vIndexDefs[i].code.toStdString());
            if (pPrice && pPrice->m_dLastPrice > 0)
            {
                m_vOverviewCards[i].qsValue     = formatPrice(pPrice->m_dLastPrice, 2);
                m_vOverviewCards[i].qsChange    = formatChange(pPrice->m_dUpDown, 2);
                m_vOverviewCards[i].qsChangePct = formatChangePct(pPrice->m_dUpDownRate);
                m_vOverviewCards[i].qsColorName = colorNameForChange(pPrice->m_dUpDown);
            }
            else
            {
                m_vOverviewCards[i].qsValue     = QStringLiteral("--");
                m_vOverviewCards[i].qsChange    = QStringLiteral("--");
                m_vOverviewCards[i].qsChangePct = QStringLiteral("--");
                m_vOverviewCards[i].qsColorName = QString();
            }
        }
        syncOverviewModel();
    }

    void CHomeModel::refreshWatchlist()
    {
        std::vector<r_uint64> vKeys = tkd::CWatchlistManager::instance()->getWatchlist();
        m_vWatchlist.clear();

        for (r_int32 i = 0; i < (r_int32)vKeys.size(); ++i)
        {
            r_uint64 uKey = vKeys[i];

            // 获取合约信息 (名称/代码)
            tks::CStockInstrumentDetailPtr pDetail = tkd::CInstrumentCenter::instance()->getInstrument(uKey);
            QString qsCode = pDetail ? QString::fromStdString(pDetail->m_stock.m_strInstrumentID) : QStringLiteral("--");
            QString qsName = pDetail ? QString::fromStdString(pDetail->m_stock.m_strInstrumentName) : QStringLiteral("--");

            // 获取实时价格
            tks::CStockInstrumentPricePtr pPrice = tkd::CQuotePriceCenter::instance()->getPrice(uKey);

            if (pPrice && pPrice->m_dLastPrice > 0)
            {
                m_vWatchlist.append(WatchlistData{
                    qsCode,
                    qsName,
                    formatPrice(pPrice->m_dLastPrice, 2),
                    formatChangePct(pPrice->m_dUpDownRate),
                    formatVolume(pPrice->m_dVolume),
                    colorNameForChange(pPrice->m_dUpDown)
                });
            }
            else
            {
                m_vWatchlist.append(WatchlistData{
                    qsCode,
                    qsName,
                    QStringLiteral("--"),
                    QStringLiteral("--"),
                    QStringLiteral("--"),
                    QString()
                });
            }
        }

        // 如果自选为空, 显示静态示例数据 (与原 CHomeWatchlistPage 一致)
        if (m_vWatchlist.isEmpty())
        {
            m_vWatchlist.append(WatchlistData{ QStringLiteral("600519"), QStringLiteral("贵州茅台"), QStringLiteral("1725.30"), QStringLiteral("+1.25%"), QStringLiteral("2.3万手"),  QStringLiteral("CLR_Price_Up")   });
            m_vWatchlist.append(WatchlistData{ QStringLiteral("000001"), QStringLiteral("平安银行"), QStringLiteral("11.35"),   QStringLiteral("+0.89%"), QStringLiteral("15.6万手"), QStringLiteral("CLR_Price_Up")   });
            m_vWatchlist.append(WatchlistData{ QStringLiteral("601318"), QStringLiteral("中国平安"), QStringLiteral("48.20"),   QStringLiteral("+2.10%"), QStringLiteral("8.5万手"),  QStringLiteral("CLR_Price_Up")   });
            m_vWatchlist.append(WatchlistData{ QStringLiteral("000858"), QStringLiteral("五粮液"),   QStringLiteral("168.50"),  QStringLiteral("-0.32%"), QStringLiteral("3.1万手"),  QStringLiteral("CLR_Price_Down") });
        }

        // 模型层按行比较, 只对变化行发 dataChanged, 委托原地更新
        syncWatchlistModel();
    }

    void CHomeModel::refreshSegmentStats()
    {
        tkq::ESecurityDomain eType = tksc::CClientManager::instance()->getSecurityDomain();
        const std::vector<tkd::MarketStats>& segStats =
            (eType == tkq::TKSD_FUTURE || eType == tkq::TKSD_OPTION)
            ? tkd::CFutureStatsCollector::instance()->getSegmentStats()
            : tkd::CMarketStatsCollector::instance()->getSegmentStats();

        // 获取板块名称列表
        const std::vector<tkd::SegmentDef>& segDefs =
            (eType == tkq::TKSD_FUTURE || eType == tkq::TKSD_OPTION)
            ? tkd::CFutureStatsCollector::segments()
            : tkd::CMarketStatsCollector::segments();

        QStringList segNames;
        if (eType == tkq::TKSD_FUTURE || eType == tkq::TKSD_OPTION)
            segNames = s_futureSegNames;
        else
        {
            for (r_int32 i = 0; i < (r_int32)segDefs.size(); ++i)
                segNames.append(QString::fromStdString(segDefs[i].name));
        }

        m_vSegmentStats.clear();
        m_vDistStats.clear();

        for (r_int32 i = 0; i < (r_int32)segStats.size() && i < segNames.size(); ++i)
        {
            const tkd::MarketStats& stat = segStats[i];

            m_vSegmentStats.append(SegStatData{
                segNames[i],
                stat.nUp,
                stat.nDown,
                stat.nFlat,
                stat.nLimitUp,
                stat.nLimitDown,
                stat.dTotalAmount,
                stat.dTotalVolume
            });

            // 涨跌幅分布 (11 buckets)
            DistStatData dist;
            dist.qsName = segNames[i];
            for (r_int32 j = 0; j < 11; ++j)
                dist.vDist.append(stat.nDist[j]);
            m_vDistStats.append(dist);
        }

        // 模型层按行比较, 只对变化行发 dataChanged, 委托原地更新
        syncSegmentModels();
    }

    void CHomeModel::onPriceRefreshTick()
    {
        m_bPriceDirty = false;
        if (!m_bActive)
            return;
        switch (m_nCurrentPage)
        {
        case 0: refreshOverview(); break;
        case 1: refreshWatchlist(); break;
        default: break;
        }
    }

    void CHomeModel::ensureRefreshTimer()
    {
        if (m_nRefreshTimerID >= 0)
            return;
        // 隐藏时不启动刷新
        if (!m_bActive)
            return;
        // 100ms 节流: 价格回调可能高频, 合并到一次刷新
        m_nRefreshTimerID = startTimer(100);
    }

    QString CHomeModel::colorNameForChange(double dUpDown) const
    {
        if (dUpDown > 0)
            return QStringLiteral("CLR_Price_Up");
        if (dUpDown < 0)
            return QStringLiteral("CLR_Price_Down");
        return QString();
    }

    QString CHomeModel::formatPrice(double dValue, r_int32 nPrecision) const
    {
        if (dValue <= 0)
            return QStringLiteral("--");
        return QString::number(dValue, 'f', nPrecision);
    }

    QString CHomeModel::formatChange(double dValue, r_int32 nPrecision) const
    {
        if (std::abs(dValue) < 1e-9)
            return QStringLiteral("0.00");
        QString qsSign = dValue > 0 ? QStringLiteral("+") : QString();
        return qsSign + QString::number(dValue, 'f', nPrecision);
    }

    QString CHomeModel::formatChangePct(double dValue) const
    {
        if (std::abs(dValue) < 1e-9)
            return QStringLiteral("0.00%");
        QString qsSign = dValue > 0 ? QStringLiteral("+") : QString();
        return qsSign + QString::number(dValue, 'f', 2) + QStringLiteral("%");
    }

    QString CHomeModel::formatVolume(double dValue) const
    {
        if (dValue <= 0)
            return QStringLiteral("--");
        if (dValue >= 10000)
            return QString::number(dValue / 10000.0, 'f', 1) + QStringLiteral("万手");
        return QString::number(dValue, 'f', 0) + QStringLiteral("手");
    }

    void CHomeModel::timerEvent(QTimerEvent* e)
    {
        r_int32 nID = e->timerId();
        if (nID == m_nRefreshTimerID)
        {
            killTimer(m_nRefreshTimerID);
            m_nRefreshTimerID = -1;
            onPriceRefreshTick();
        }
        else if (nID == m_nOverviewTimerID)
        {
            // 3s 刷新当前可见页 (隐藏时定时器已停, 不会跑到这里)
            if (!m_bActive)
                return;
            if (m_nCurrentPage == 0)
            {
                refreshSegmentStats();
                refreshOverview();
            }
            else if (m_nCurrentPage == 1)
            {
                refreshWatchlist();
            }
        }
    }

    /************************************************************************/
    /* class CHomeView                                                      */
    /************************************************************************/
    CHomeView::CHomeView(QWidget* pParent)
        : CQmlWidget(pParent)
        , m_pHomeModel(nullptr)
    {
        setObjectName(QStringLiteral("home_view"));

        m_pHomeModel = new CHomeModel(this);

        loadQml();
    }

    CHomeView::~CHomeView()
    {
    }

    QUrl CHomeView::qmlSource() const
    {
        return QUrl(QStringLiteral("qrc:/homepanel/qml/HomeView.qml"));
    }

    void CHomeView::registerContext(QQmlContext* ctx)
    {
        ctx->setContextProperty(QStringLiteral("homeModel"), m_pHomeModel);
    }

    void CHomeView::showEvent(QShowEvent* e)
    {
        CQmlWidget::showEvent(e);
        if (m_pHomeModel)
            m_pHomeModel->setActive(true);
    }

    void CHomeView::hideEvent(QHideEvent* e)
    {
        if (m_pHomeModel)
            m_pHomeModel->setActive(false);
        CQmlWidget::hideEvent(e);
    }

    void CHomeView::setCurrentPageIndex(r_int32 nIndex)
    {
        m_pHomeModel->setCurrentPageIndex(nIndex);
    }

} // namespace tkc
