/**
 *  @file    CStatusBarView.cpp
 *  @brief   状态栏 QML 视图实现 - 深色科技风
 *  @author  hxp
 *  @since   2023-08-29
 *
 *  重构说明（2026-12-21）：
 *    - 由 QPainter 自绘改为 QML 声明式渲染
 *    - 数据订阅（指数/自选股/期货/连接状态）保留在 CStatusBarModel 中
 *    - 竖向轮播指数、横向滚动自选股、消息轮播由 QML Timer 驱动
 *    - 点击事件由 QML → statusModel.zoneClicked → C++ deliverEvent
 */

#include "CStatusBarView.h"
#include "CMessageDialog.h"
#include "CQuoteConfigDialog.h"
#include <Client/ClientManager/CClientManager.h>
#include <DataCenter/CInstrumentCenter.h>
#include <DataCenter/CQuotePriceCenter.h>
#include <DataCenter/CWatchlistManager.h>
#include <Quote/tks_QuoteStructs.h>
#include <quoter/QuoteMeta.h>
#include <UiResource/CThemeManager.h>
#include <UiEvent/eventDef.h>
#include <QWidget/BaseDialog/CMessageBox.h>

using namespace tkb;

namespace tkc
{
    /************************************************************************/
    /* class CStatusBarModel                                                */
    /************************************************************************/
    CStatusBarModel::CStatusBarModel(QObject* pParent)
        : QObject(pParent)
        , m_nCurMsg(0)
        , m_nUnread(0)
        , m_bTradeConnected(true)       // Mock：交易客户端未实现，恒显示已连接
        , m_nQuoteConnState(0)          // offline
        , m_bFutureDomain(false)
        , m_bPriceDirty(false)
        , m_nClockTimerID(-1)
        , m_nMsgTimerID(-1)
        , m_nRefreshTimerID(-1)
    {
        // 指数 stock keys（上证/深证成指/创业板指/沪深300/科创50）
        m_vIndexKeys = {
            tku::hash(MARKET_SHANGHAI.str + "000001"),
            tku::hash(MARKET_SHENZHEN.str + "399001"),
            tku::hash(MARKET_SHENZHEN.str + "399006"),
            tku::hash(MARKET_SHANGHAI.str + "000300"),
            tku::hash(MARKET_SHANGHAI.str + "000688"),
        };

        // 初始填充指数名称（价格待实时更新）
        m_vIndices = {
            { QStringLiteral("上证指数"), QStringLiteral("--"), QStringLiteral("--"), QStringLiteral("--"), CLR_TXT_Normal },
            { QStringLiteral("深证成指"), QStringLiteral("--"), QStringLiteral("--"), QStringLiteral("--"), CLR_TXT_Normal },
            { QStringLiteral("创业板指"), QStringLiteral("--"), QStringLiteral("--"), QStringLiteral("--"), CLR_TXT_Normal },
            { QStringLiteral("沪深300"),  QStringLiteral("--"), QStringLiteral("--"), QStringLiteral("--"), CLR_TXT_Normal },
            { QStringLiteral("科创50"),   QStringLiteral("--"), QStringLiteral("--"), QStringLiteral("--"), CLR_TXT_Normal },
        };
        m_vStockIndices = m_vIndices;

        // 时钟定时器 (1s)
        m_nClockTimerID = startTimer(1000);

        // 消息轮播定时器 (4s)
        m_nMsgTimerID = startTimer(4000);

        // ── 订阅指数实时价格 ──
        refreshIndices();
        m_indexPriceConn = tkd::CQuotePriceCenter::instance()->connectPriceChanged(
            m_vIndexKeys, [this](const std::vector<tks::CStockInstrumentPricePtr>&) {
                QPointer<CStatusBarModel> pThis(this);
                QMetaObject::invokeMethod(this, [pThis]() {
                    if (!pThis) return;
                    pThis->m_bPriceDirty = true;
                }, Qt::QueuedConnection);
            });

        // ── 启动合流刷新定时器 (1000ms 固定周期，不自我关闭) ──
        m_nRefreshTimerID = startTimer(1000);

        // ── 订阅自选股列表变更 + 实时价格 ──
        refreshWatchlist();
        m_watchlistChangedConn = tkd::CWatchlistManager::instance()->connectChanged([this]() {
                QPointer<CStatusBarModel> pThis(this);
                QMetaObject::invokeMethod(this, [pThis]() {
                    if (!pThis) return;
                    pThis->refreshWatchlist();
                    pThis->m_watchlistPriceConn = tkd::CQuotePriceCenter::instance()->connectPriceChanged(
                        tkd::CWatchlistManager::instance()->getWatchlist(),
                        [pThis](const std::vector<tks::CStockInstrumentPricePtr>&) {
                            QPointer<CStatusBarModel> pInner(pThis);
                            QMetaObject::invokeMethod(pThis, [pInner]() {
                                if (!pInner) return;
                                pInner->m_bPriceDirty = true;
                            }, Qt::QueuedConnection);
                        });
                }, Qt::QueuedConnection);
            });

        // 初始订阅自选股价格
        m_watchlistPriceConn = tkd::CQuotePriceCenter::instance()->connectPriceChanged(
            tkd::CWatchlistManager::instance()->getWatchlist(),
            [this](const std::vector<tks::CStockInstrumentPricePtr>&) {
                QPointer<CStatusBarModel> pThis(this);
                QMetaObject::invokeMethod(this, [pThis]() {
                    if (!pThis) return;
                    pThis->m_bPriceDirty = true;
                }, Qt::QueuedConnection);
            });

        // 行情连接状态
        QPointer<CStatusBarModel> pThis(this);
        tksc::CClientManager::instance()->onQuoteConnChanged([pThis]() {
            QMetaObject::invokeMethod(pThis, [pThis]() {
                if (pThis) pThis->updateQuoteConnState();
            }, Qt::QueuedConnection);
        });
        updateQuoteConnState();

        // ── 期货指数 ──
        m_futurePriceConn = tkd::CQuotePriceCenter::instance()->connectFuturePriceChanged(
            [this](const std::vector<tks::CFutureInstrumentPricePtr>& prices) {
                decltype(m_futureIndexKeySet) keySetCopy;
                {
                    std::lock_guard<std::mutex> lock(m_futureIndexKeySetMutex);
                    if (m_futureIndexKeySet.empty())
                        return;
                    keySetCopy = m_futureIndexKeySet;
                }
                bool bMatch = false;
                for (const tks::CFutureInstrumentPricePtr& ptr : prices)
                {
                    if (!ptr) continue;
                    r_uint64 uKey = tku::hash(ptr->m_stock.m_strExchangeID + ptr->m_stock.m_strInstrumentID);
                    if (keySetCopy.count(uKey))
                    {
                        bMatch = true;
                        break;
                    }
                }
                if (!bMatch)
                    return;
                QPointer<CStatusBarModel> pThis(this);
                QMetaObject::invokeMethod(this, [pThis]() {
                    if (!pThis) return;
                    pThis->m_bPriceDirty = true;
                }, Qt::QueuedConnection);
            });

        m_futureInstrumentsConn = tkd::CInstrumentCenter::instance()->connectFutureInstrumentsChanged(
            [this]() {
                QPointer<CStatusBarModel> pThis(this);
                QMetaObject::invokeMethod(this, [pThis]() {
                    if (!pThis) return;
                    pThis->rebuildFutureIndexKeys();
                }, Qt::QueuedConnection);
            });
        rebuildFutureIndexKeys();

        // 域切换
        m_securityDomainConn = tksc::CClientManager::instance()->connectSecurityDomainChanged(
            [this]() {
                QPointer<CStatusBarModel> pThis(this);
                QMetaObject::invokeMethod(this, [pThis]() {
                    if (!pThis) return;
                    // 状态栏始终展示股票指数，不切换期货指数
                }, Qt::QueuedConnection);
            });
    }

    CStatusBarModel::~CStatusBarModel()
    {
        if (m_nClockTimerID >= 0) killTimer(m_nClockTimerID);
        if (m_nMsgTimerID >= 0) killTimer(m_nMsgTimerID);
        if (m_nRefreshTimerID >= 0) killTimer(m_nRefreshTimerID);
    }

    /************************************************************************/
    /* QML 属性                                                             */
    /************************************************************************/

    QVariantList CStatusBarModel::indices() const
    {
        QVariantList vList;
        for (r_int32 nIndex = 0; nIndex < m_vIndices.size(); ++nIndex)
        {
            const IndexItem& item = m_vIndices[nIndex];
            vList.append(QVariantMap{
                { QStringLiteral("name"),      item.m_qsName },
                { QStringLiteral("value"),     item.m_qsValue },
                { QStringLiteral("change"),    item.m_qsChange },
                { QStringLiteral("changePct"), item.m_qsChangePct },
                { QStringLiteral("colorName"), colorName(item.m_eColorID) },
            });
        }
        return vList;
    }

    QVariantList CStatusBarModel::watchlist() const
    {
        QVariantList vList;
        for (r_int32 nIndex = 0; nIndex < m_vWatchlist.size(); ++nIndex)
        {
            const WatchItem& item = m_vWatchlist[nIndex];
            vList.append(QVariantMap{
                { QStringLiteral("name"),      item.m_qsName },
                { QStringLiteral("price"),     item.m_qsPrice },
                { QStringLiteral("change"),    item.m_qsChange },
                { QStringLiteral("changePct"), item.m_qsChangePct },
                { QStringLiteral("colorName"), colorName(item.m_eColorID) },
            });
        }
        return vList;
    }

    QStringList CStatusBarModel::watchNames() const
    {
        QStringList v;
        for (r_int32 i = 0; i < m_vWatchlist.size(); ++i)
            v.append(m_vWatchlist[i].m_qsName);
        return v;
    }

    QStringList CStatusBarModel::watchPrices() const
    {
        QStringList v;
        for (r_int32 i = 0; i < m_vWatchlist.size(); ++i)
            v.append(m_vWatchlist[i].m_qsPrice);
        return v;
    }

    QStringList CStatusBarModel::watchChanges() const
    {
        QStringList v;
        for (r_int32 i = 0; i < m_vWatchlist.size(); ++i)
            v.append(m_vWatchlist[i].m_qsChange);
        return v;
    }

    QStringList CStatusBarModel::watchChangePcts() const
    {
        QStringList v;
        for (r_int32 i = 0; i < m_vWatchlist.size(); ++i)
            v.append(m_vWatchlist[i].m_qsChangePct);
        return v;
    }

    QStringList CStatusBarModel::watchColors() const
    {
        QStringList v;
        for (r_int32 i = 0; i < m_vWatchlist.size(); ++i)
            v.append(colorName(m_vWatchlist[i].m_eColorID));
        return v;
    }

    QString CStatusBarModel::currentMessage() const
    {
        if (m_vNotifications.isEmpty())
            return QStringLiteral("暂无消息");
        const NotificationItem& msg = m_vNotifications[m_nCurMsg % m_vNotifications.size()];
        return msg.m_qsText;
    }

    QString CStatusBarModel::messageCategory() const
    {
        if (m_vNotifications.isEmpty())
            return QStringLiteral("");
        const NotificationItem& msg = m_vNotifications[m_nCurMsg % m_vNotifications.size()];
        switch (msg.m_nCategory)
        {
        case tksc::MSG_CAT_INIT:   return QStringLiteral("初始化");
        case tksc::MSG_CAT_QUOTE:  return QStringLiteral("行情");
        case tksc::MSG_CAT_TRADE:  return QStringLiteral("交易");
        case tksc::MSG_CAT_SYSTEM: return QStringLiteral("系统");
        default:                   return QStringLiteral("提示");
        }
    }

    QString CStatusBarModel::messageColor() const
    {
        if (m_vNotifications.isEmpty())
            return colorName(CLR_TXT_Normal);
        const NotificationItem& msg = m_vNotifications[m_nCurMsg % m_vNotifications.size()];
        if (msg.m_nSeverity == NOTIF_SEVERITY_ERROR)
            return colorName(CLR_StatusDanger);
        if (msg.m_nSeverity == NOTIF_SEVERITY_WARN)
            return colorName(CLR_PrimaryNormal);
        if (msg.m_nCategory == tksc::MSG_CAT_QUOTE || msg.m_nCategory == tksc::MSG_CAT_TRADE)
            return colorName(CLR_PrimaryNormal);
        return colorName(CLR_TXT_Normal);
    }

    r_int32 CStatusBarModel::unreadCount() const
    {
        return m_nUnread;
    }

    r_int32 CStatusBarModel::quoteConnState() const
    {
        return m_nQuoteConnState;
    }

    bool CStatusBarModel::tradeConnected() const
    {
        return m_bTradeConnected;
    }

    QString CStatusBarModel::clockText() const
    {
        return QDateTime::currentDateTime().toString("HH:mm:ss");
    }

    /************************************************************************/
    /* 外部接口                                                             */
    /************************************************************************/

    void CStatusBarModel::addMessage(const QString& qsText, r_int32 nSeverity, r_int32 nCategory)
    {
        NotificationItem item;
        item.m_qsText    = qsText;
        item.m_time      = QDateTime::currentDateTime();
        item.m_nSeverity = nSeverity;
        item.m_nCategory = nCategory;
        m_vNotifications.append(item);
        while (m_vNotifications.size() > 500)
            m_vNotifications.removeFirst();
        ++m_nUnread;
        m_nCurMsg = m_vNotifications.size() - 1;
        emit messageChanged();
        emit unreadChanged();
        emit notificationsChanged();
    }

    void CStatusBarModel::markAllRead()
    {
        if (m_nUnread == 0)
            return;
        m_nUnread = 0;
        emit unreadChanged();
    }

    void CStatusBarModel::clearMessages()
    {
        m_vNotifications.clear();
        m_nUnread = 0;
        emit messageChanged();
        emit unreadChanged();
        emit notificationsChanged();
    }

    void CStatusBarModel::updateQuoteConnState()
    {
        tksc::CClientManager* pMgr = tksc::CClientManager::instance();
        bool bNormal = pMgr->isNormalQuoteConnected();
        bool bCentralConfigured = (pMgr->activeCentralizedIndex() >= 0);
        bool bCentral = bCentralConfigured && pMgr->isCentralizedQuoteConnected();

        r_int32 nNewState;
        if (bNormal && (!bCentralConfigured || bCentral))
            nNewState = 2;  // online
        else if (bNormal || bCentral)
            nNewState = 1;  // partial
        else
            nNewState = 0;  // offline

        if (m_nQuoteConnState == nNewState)
            return;
        m_nQuoteConnState = nNewState;
        emit connStateChanged();
    }

    /************************************************************************/
    /* QML 可调用                                                           */
    /************************************************************************/

    void CStatusBarModel::onZoneClicked(r_int32 nZoneID)
    {
        emit zoneClicked(nZoneID);
    }

    QVariantList CStatusBarModel::allNotifications() const
    {
        QVariantList vList;
        for (r_int32 nIndex = m_vNotifications.size() - 1; nIndex >= 0; --nIndex)
        {
            const NotificationItem& item = m_vNotifications[nIndex];
            QString qsCatText;
            switch (item.m_nCategory)
            {
            case tksc::MSG_CAT_INIT:   qsCatText = QStringLiteral("初始化"); break;
            case tksc::MSG_CAT_QUOTE:  qsCatText = QStringLiteral("行情");   break;
            case tksc::MSG_CAT_TRADE:  qsCatText = QStringLiteral("交易");   break;
            case tksc::MSG_CAT_SYSTEM: qsCatText = QStringLiteral("系统");   break;
            default:                   qsCatText = QStringLiteral("提示");   break;
            }
            vList.append(QVariantMap{
                { QStringLiteral("text"),     item.m_qsText },
                { QStringLiteral("category"), qsCatText },
                { QStringLiteral("time"),     item.m_time.toString("HH:mm:ss") },
                { QStringLiteral("severity"), item.m_nSeverity },
            });
        }
        return vList;
    }

    void CStatusBarModel::markNotificationsRead()
    {
        markAllRead();
    }

    void CStatusBarModel::clearAllNotifications()
    {
        clearMessages();
    }

    /************************************************************************/
    /* 内部数据刷新                                                         */
    /************************************************************************/

    void CStatusBarModel::refreshIndices()
    {
        tkd::CQuotePriceCenter* pPrice = tkd::CQuotePriceCenter::instance();
        if (!pPrice) return;

        for (size_t nIndex = 0; nIndex < m_vIndexKeys.size() && nIndex < (size_t)m_vIndices.size(); ++nIndex)
        {
            tks::CStockInstrumentPricePtr ptrPrice = pPrice->getPrice(m_vIndexKeys[nIndex]);
            if (!ptrPrice || tku::isLessEqual(ptrPrice->m_dLastPrice, 0.0))
                continue;

            r_int32 nDecimals = priceDecimals(ptrPrice->m_stock.m_uSecurityID);
            m_vIndices[(r_int32)nIndex].m_qsValue = QString::number(ptrPrice->m_dLastPrice, 'f', nDecimals);
            double dUpDown = ptrPrice->m_dUpDown;
            m_vIndices[(r_int32)nIndex].m_eColorID = tku::isGreater(dUpDown, 0.0) ? CLR_Price_Up
                                                     : tku::isLess(dUpDown, 0.0)  ? CLR_Price_Down
                                                     : CLR_TXT_Normal;
            m_vIndices[(r_int32)nIndex].m_qsChange = (tku::isGreater(dUpDown, 0.0) ? "+" : "") + QString::number(dUpDown, 'f', nDecimals);
            m_vIndices[(r_int32)nIndex].m_qsChangePct = QString::number(ptrPrice->m_dUpDownRate, 'f', 2) + "%";
        }
        m_vStockIndices = m_vIndices;
        emit indicesChanged();
    }

    void CStatusBarModel::refreshWatchlist()
    {
        std::vector<r_uint64> watchKeys = tkd::CWatchlistManager::instance()->getWatchlist();
        tkd::CQuotePriceCenter* pPrice = tkd::CQuotePriceCenter::instance();
        tkd::CInstrumentCenter* pIns = tkd::CInstrumentCenter::instance();

        // 先构建新列表，再和旧列表比较，避免因 instrument 缺失导致每次 sizeChanged=true
        QList<WatchItem> vNew;
        for (size_t nIndex = 0; nIndex < watchKeys.size(); ++nIndex)
        {
            tks::CStockInstrumentDetailPtr ptrIns = pIns ? pIns->getInstrument(watchKeys[nIndex]) : nullptr;
            if (!ptrIns)
                continue;

            WatchItem item;
            item.m_qsName = tkb::sToTr(ptrIns->m_stock.m_strInstrumentName);

            tks::CStockInstrumentPricePtr ptrPrice = pPrice ? pPrice->getPrice(watchKeys[nIndex]) : nullptr;
            if (ptrPrice && tku::isGreaterThanZero(ptrPrice->m_dLastPrice))
            {
                r_int32 nDecimals = priceDecimals(ptrPrice->m_stock.m_uSecurityID);
                item.m_qsPrice = QString::number(ptrPrice->m_dLastPrice, 'f', nDecimals);
                double dUpDown = ptrPrice->m_dUpDown;
                item.m_eColorID = tku::isGreater(dUpDown, 0.0) ? CLR_Price_Up
                             : tku::isLess(dUpDown, 0.0)  ? CLR_Price_Down
                             : CLR_TXT_Normal;
                item.m_qsChange = (tku::isGreater(dUpDown, 0.0) ? "+" : "") + QString::number(dUpDown, 'f', nDecimals);
                item.m_qsChangePct = QString::number(ptrPrice->m_dUpDownRate, 'f', 2) + "%";
            }
            else
            {
                item.m_qsPrice = QStringLiteral("--");
                item.m_qsChange = QStringLiteral("--");
                item.m_qsChangePct = QStringLiteral("--");
                item.m_eColorID = CLR_TXT_Normal;
            }
            vNew.append(item);
        }

        bool bSizeChanged = (vNew.size() != m_vWatchlist.size());
        bool bDataChanged = bSizeChanged;
        if (!bDataChanged)
        {
            for (r_int32 i = 0; i < vNew.size(); ++i)
            {
                const WatchItem& a = m_vWatchlist[i];
                const WatchItem& b = vNew[i];
                if (a.m_qsName != b.m_qsName || a.m_qsPrice != b.m_qsPrice
                    || a.m_qsChange != b.m_qsChange || a.m_qsChangePct != b.m_qsChangePct
                    || a.m_eColorID != b.m_eColorID)
                {
                    bDataChanged = true;
                    break;
                }
            }
        }
        if (!bDataChanged)
            return;
        m_vWatchlist = vNew;

        if (bSizeChanged)
            emit watchlistChanged();
        else
            emit watchlistUpdated();
    }

    void CStatusBarModel::rebuildFutureIndexKeys()
    {
        m_vFutureIndexKeys.clear();
        m_vFutureIndices.clear();

        boost::shared_ptr<const unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr> > pFutures =
            tkd::CInstrumentCenter::instance()->getFutureInstruments();
        if (!pFutures || pFutures->empty())
            return;

        unordered_map<string, tks::CFutureInstrumentDetailPtr> mainByExchange;
        unordered_map<string, tks::CFutureInstrumentDetailPtr> fallbackByExchange;
        for (const std::pair<const r_uint64, tks::CFutureInstrumentDetailPtr>& entry : *pFutures)
        {
            if (!entry.second) continue;
            const string& strMarket = entry.second->m_stock.m_strExchangeID;
            if (entry.second->m_nMainContract == 1)
            {
                if (mainByExchange.find(strMarket) == mainByExchange.end())
                    mainByExchange[strMarket] = entry.second;
            }
            else
            {
                if (fallbackByExchange.find(strMarket) == fallbackByExchange.end())
                    fallbackByExchange[strMarket] = entry.second;
            }
        }

        std::unordered_set<r_uint64> localKeySet;
        for (const std::pair<const std::string, tks::CFutureInstrumentDetailPtr>& mp : mainByExchange)
        {
            const tks::CFutureInstrumentDetailPtr& ptrIns = mp.second;
            if (!ptrIns) continue;
            r_uint64 uKey = tku::hash(ptrIns->m_stock.m_strExchangeID +
                                       ptrIns->m_stock.m_strInstrumentID);
            m_vFutureIndexKeys.push_back(uKey);
            localKeySet.insert(uKey);
            m_vFutureIndices.append({
                tkb::sToTr(ptrIns->m_stock.m_strInstrumentName),
                QStringLiteral("--"), QStringLiteral("--"), QStringLiteral("--"), CLR_TXT_Normal
            });
        }
        for (const std::pair<const std::string, tks::CFutureInstrumentDetailPtr>& mp : fallbackByExchange)
        {
            if (mainByExchange.find(mp.first) != mainByExchange.end())
                continue;
            const tks::CFutureInstrumentDetailPtr& ptrIns = mp.second;
            if (!ptrIns) continue;
            r_uint64 uKey = tku::hash(ptrIns->m_stock.m_strExchangeID +
                                       ptrIns->m_stock.m_strInstrumentID);
            m_vFutureIndexKeys.push_back(uKey);
            localKeySet.insert(uKey);
            m_vFutureIndices.append({
                tkb::sToTr(ptrIns->m_stock.m_strInstrumentName),
                QStringLiteral("--"), QStringLiteral("--"), QStringLiteral("--"), CLR_TXT_Normal
            });
        }

        {
            std::lock_guard<std::mutex> lock(m_futureIndexKeySetMutex);
            m_futureIndexKeySet = std::move(localKeySet);
        }
    }

    void CStatusBarModel::refreshFutureIndices()
    {
        if (m_vFutureIndexKeys.empty())
            return;

        tkd::CQuotePriceCenter* pPrice = tkd::CQuotePriceCenter::instance();
        if (!pPrice) return;

        for (size_t nIndex = 0; nIndex < m_vFutureIndexKeys.size() && nIndex < (size_t)m_vFutureIndices.size(); ++nIndex)
        {
            tks::CFutureInstrumentPricePtr ptrPrice = pPrice->getFuturePrice(m_vFutureIndexKeys[nIndex]);
            if (!ptrPrice || tku::isLessEqual(ptrPrice->m_dLastPrice, 0.0))
                continue;

            r_int32 nDecimals = 2;
            m_vFutureIndices[(r_int32)nIndex].m_qsValue = QString::number(ptrPrice->m_dLastPrice, 'f', nDecimals);
            double dUpDown = ptrPrice->m_dUpDown;
            m_vFutureIndices[(r_int32)nIndex].m_eColorID = tku::isGreater(dUpDown, 0.0) ? CLR_Price_Up
                                                          : tku::isLess(dUpDown, 0.0)  ? CLR_Price_Down
                                                          : CLR_TXT_Normal;
            m_vFutureIndices[(r_int32)nIndex].m_qsChange = (tku::isGreater(dUpDown, 0.0) ? "+" : "") + QString::number(dUpDown, 'f', nDecimals);
            m_vFutureIndices[(r_int32)nIndex].m_qsChangePct = QString::number(ptrPrice->m_dUpDownRate, 'f', 2) + "%";
        }
    }

    QString CStatusBarModel::colorName(tkb::EThemeColor eColor) const
    {
        switch (eColor)
        {
        case CLR_Price_Up:    return QStringLiteral("CLR_Price_Up");
        case CLR_Price_Down:  return QStringLiteral("CLR_Price_Down");
        case CLR_Price_Flat:  return QStringLiteral("CLR_Price_Flat");
        default:              return QStringLiteral("CLR_TXT_Normal");
        }
    }

    void CStatusBarModel::timerEvent(QTimerEvent* e)
    {
        r_int32 nID = e->timerId();
        if (nID == m_nClockTimerID)
        {
            emit clockChanged();
        }
        else if (nID == m_nMsgTimerID)
        {
            if (!m_vNotifications.isEmpty())
            {
                m_nCurMsg = (m_nCurMsg + 1) % m_vNotifications.size();
                emit messageChanged();
            }
        }
        else if (nID == m_nRefreshTimerID)
        {
            // 合流节流：1000ms 固定周期，只在有脏标记时刷新，不自我关闭
            if (m_bPriceDirty)
            {
                m_bPriceDirty = false;
                if (m_bFutureDomain)
                    refreshFutureIndices();
                refreshIndices();
                refreshWatchlist();
            }
        }
    }

    /************************************************************************/
    /* class CStatusBarView                                                 */
    /************************************************************************/
    CStatusBarView::CStatusBarView(QWidget* pParent)
        : CQmlWidget(pParent)
        , m_pStatusModel(nullptr)
    {
        setObjectName(QStringLiteral("status_bar_view"));
        setFixedHeight(34);

        m_pStatusModel = new CStatusBarModel(this);

        // QML zoneClicked → deliverEvent 转发到事件链
        connect(m_pStatusModel, &CStatusBarModel::zoneClicked, this, [this](r_int32 nZoneID) {
            switch (nZoneID)
            {
            case CStatusBarModel::ZONE_INDEX:
                deliverEvent(tkb::EVT_STATUSBAR_INDEX_CLICK);
                break;
            case CStatusBarModel::ZONE_WATCH:
                deliverEvent(tkb::EVT_STATUSBAR_WATCHLIST_CLICK);
                break;
            case CStatusBarModel::ZONE_TRADE:
                {
                    tkb::CMessageBox::information(this, QStringLiteral("交易服务"),
                        QStringLiteral("交易服务尚未实现（Mock），暂不支持修改地址。"));
                }
                break;
            case CStatusBarModel::ZONE_QUOTE:
                {
                    CQuoteConfigDialog dlg(this);
                    if (dlg.exec() == QDialog::Accepted)
                    {
                        tksc::CClientManager* pMgr = tksc::CClientManager::instance();
                        const std::vector<tksc::QuoteSourceItem>& sources = pMgr->quoteSources();
                        r_int32 nNormal = pMgr->activeNormalIndex();
                        r_int32 nCentral = pMgr->activeCentralizedIndex();

                        QString qsMsg;
                        if (nNormal >= 0 && nNormal < (r_int32)sources.size()
                            && sources[nNormal].nSubMode == tksc::XTQM_NORMAL)
                        {
                            const tksc::QuoteSourceConfig& cfg = sources[nNormal].config;
                            qsMsg += QStringLiteral("普通：%1:%2").arg(
                                QString::fromStdString(cfg.strHost)).arg(cfg.nPort);
                        }
                        if (nCentral >= 0 && nCentral < (r_int32)sources.size()
                            && sources[nCentral].nSubMode == tksc::XTQM_CENTRALIZED)
                        {
                            const tksc::QuoteSourceConfig& cfg = sources[nCentral].config;
                            if (!qsMsg.isEmpty()) qsMsg += "  |  ";
                            qsMsg += QStringLiteral("集中：%1:%2").arg(
                                QString::fromStdString(cfg.strHost)).arg(cfg.nPort);
                        }
                        if (qsMsg.isEmpty())
                            qsMsg = QStringLiteral("行情源未连接");
                        m_pStatusModel->addMessage(QStringLiteral("行情源：%1").arg(qsMsg), NOTIF_SEVERITY_INFO, tksc::MSG_CAT_QUOTE);
                    }
                }
                break;
            case CStatusBarModel::ZONE_MSG:
                {
                    CMessageDialog dlg(this);
                    dlg.setNotifications(m_pStatusModel->notifications());
                    // 实时推送: 对话框打开期间新消息自动更新
                    QObject::connect(m_pStatusModel, &CStatusBarModel::notificationsChanged,
                        &dlg, [&dlg, this]() {
                            dlg.setNotifications(m_pStatusModel->notifications());
                        });
                    dlg.exec();
                    m_pStatusModel->markAllRead();
                }
                break;
            default:
                break;
            }
        });

        loadQml();
    }

    CStatusBarView::~CStatusBarView()
    {
    }

    QUrl CStatusBarView::qmlSource() const
    {
        return QUrl(QStringLiteral("qrc:/statusbar/qml/StatusBarView.qml"));
    }

    void CStatusBarView::registerContext(QQmlContext* ctx)
    {
        ctx->setContextProperty(QStringLiteral("statusModel"), m_pStatusModel);
    }

    void CStatusBarView::addMessage(const QString& qsText, r_int32 nSeverity, r_int32 nCategory)
    {
        m_pStatusModel->addMessage(qsText, nSeverity, nCategory);
    }

    void CStatusBarView::updateQuoteConnState()
    {
        m_pStatusModel->updateQuoteConnState();
    }

} // namespace tkc
