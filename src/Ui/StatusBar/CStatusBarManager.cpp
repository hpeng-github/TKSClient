#include "CStatusBarManager.h"
#include "CQuoteConfigDialog.h"
#include "CMessageDialog.h"
#include <UiResource/CThemeManager.h>
#include <Client/ClientManager/CClientManager.h>
#include <DataCenter/CQuotePriceCenter.h>
#include <DataCenter/CInstrumentCenter.h>
#include <DataCenter/CWatchlistManager.h>
#include <utils/Func/strings.h>
#include <utils/Func/CMathex.h>
#include <quoter/QuoteMeta.h>
#include <Quote/tks_QuoteStructs.h>
#include <QPainter>
#include <QDateTime>
#include <QMenu>
#include <QAction>
#include <QMouseEvent>
#include <QEnterEvent>
#include <QPixmap>
#include <QPainterPath>
#include <QMessageBox>
#include <QClipboard>
#include <QApplication>
#include <QStringList>
#include <QPointer>
#include <functional>

using namespace tkb;

namespace tkc
{
    // 竖向分隔线 — 半透明白，清晰但不抢眼
    static const QColor SB_VLINE(255, 255, 255, 70);

    // ---- 区域图标类型 ----
    enum EZoneIcon
    {
        ICO_TRADE,   // 交易：公文包
        ICO_QUOTE,   // 行情：信号柱
        ICO_MSG,     // 消息：铃铛
        ICO_INDEX,   // 指数：K线
        ICO_WATCH,   // 自选：星
        ICO_CLOCK,   // 时钟
    };

    // 绘制 12px 宽的区域图标
    static void drawZoneIcon(QPainter& p, r_int32 x, r_int32 cy, EZoneIcon eIcon, const QColor& color)
    {
        p.save();
        p.setRenderHint(QPainter::Antialiasing, true);
        QPen pen(color, 1.3);
        pen.setCapStyle(Qt::RoundCap);
        p.setPen(pen);

        switch (eIcon)
        {
        case ICO_TRADE:
            {
                // 公文包
                p.setBrush(Qt::NoBrush);
                p.drawRoundedRect(QRectF(x, cy - 3, 10, 7), 1.5, 1.5);
                p.drawLine(x + 3, cy - 3, x + 3, cy - 5);
                p.drawLine(x + 7, cy - 5, x + 7, cy - 3);
                p.drawLine(x + 3, cy - 5, x + 7, cy - 5);
            }
            break;
        case ICO_QUOTE:
            {
                // 信号柱（3 根递增）
                p.setPen(Qt::NoPen);
                p.setBrush(color);
                p.drawRoundedRect(QRectF(x, cy + 1, 2.5, 4), 0.8, 0.8);
                p.drawRoundedRect(QRectF(x + 4, cy - 1, 2.5, 6), 0.8, 0.8);
                p.drawRoundedRect(QRectF(x + 8, cy - 3, 2.5, 8), 0.8, 0.8);
            }
            break;
        case ICO_MSG:
            {
                // 对话气泡：圆角矩形 + 底部小三角
                p.setBrush(color);
                p.setPen(Qt::NoPen);
                p.drawRoundedRect(QRectF(x, cy - 4, 11, 7), 2, 2);
                QPolygon tail;
                tail << QPoint(x + 2, cy + 2) << QPoint(x + 5, cy + 5) << QPoint(x + 5, cy + 2);
                p.drawPolygon(tail);
            }
            break;
        case ICO_INDEX:
            {
                // 趋势线：折线上升 + 端点
                p.setBrush(Qt::NoBrush);
                QPolygon line;
                line << QPoint(x, cy + 4) << QPoint(x + 4, cy) << QPoint(x + 8, cy + 2) << QPoint(x + 11, cy - 4);
                p.setPen(QPen(color, 1.4));
                pen.setCapStyle(Qt::RoundCap);
                pen.setJoinStyle(Qt::RoundJoin);
                p.setPen(pen);
                p.drawPolyline(line);
                p.setBrush(color);
                p.setPen(Qt::NoPen);
                p.drawEllipse(QPointF(x + 11, cy - 4), 1.5, 1.5);
            }
            break;
        case ICO_WATCH:
            {
                // 五角星
                QPolygon star;
                qreal cx = x + 5, cyc = cy;
                qreal r1 = 5, r2 = 2;
                for (r_int32 i = 0; i < 10; ++i)
                {
                    qreal r = (i % 2 == 0) ? r1 : r2;
                    qreal a = 3.14159265 / 5.0 * i - 3.14159265 / 2.0;
                    star << QPoint(r_int32(cx + r * std::cos(a)), r_int32(cyc + r * std::sin(a)));
                }
                p.setPen(Qt::NoPen);
                p.setBrush(color);
                p.drawPolygon(star);
            }
            break;
        case ICO_CLOCK:
            {
                // 时钟
                p.setBrush(Qt::NoBrush);
                p.drawEllipse(QPointF(x + 5, cy), 5, 5);
                p.drawLine(x + 5, cy, x + 5, cy - 3);
                p.drawLine(x + 5, cy, x + 7, cy + 1);
            }
            break;
        }
        p.restore();
    }

    static const r_int32 ICON_W = 16;  // 图标占位宽度（12px 图标 + 4px 间距）

    CStatusBarManager::CStatusBarManager(QWidget* parent)
        : tkb::CWidget("status_bar", parent)
        , m_nCurIndex(0)
        , m_nIndexTimerID(-1)
        , m_indexOffset(0.0)
        , m_nScrollOffset(0)
        , m_nScrollTimerID(-1)
        , m_nClockTimerID(-1)
        , m_nRefreshTimerID(-1)
        , m_bTradeConnected(true)   // Mock：交易客户端未实现，恒显示已连接
        , m_eQuoteConnState(QUOTE_OFFLINE)
        , m_nUnread(0)
        , m_nCurMsg(0)
        , m_nMsgTimerID(-1)
        , m_fmLabel(TK_FNT(tkb::FNT_StatusBar))
        , m_fmValue(TK_FNT(tkb::FNT_StatusBarValue))
        , m_bPriceDirty(false)
    {
        setFixedHeight(34);
        setBackgroundColor(tkb::CLR_StatusBar_Base);
        setCursor(Qt::PointingHandCursor);
        setCursorShape(Qt::PointingHandCursor);  // 让 CWidget::mouseMoveEvent 用此光标，避免闪烁
        setMouseTracking(true);

        // 指数 stock keys（上证/深证成指/创业板指/沪深300/科创50）
        m_indexKeys = {
            tku::hash(MARKET_SHANGHAI.str + "000001"),  // 上证指数
            tku::hash(MARKET_SHENZHEN.str + "399001"),  // 深证成指
            tku::hash(MARKET_SHENZHEN.str + "399006"),  // 创业板指
            tku::hash(MARKET_SHANGHAI.str + "000300"),  // 沪深300
            tku::hash(MARKET_SHANGHAI.str + "000688"),  // 科创50
        };

        // 初始填充指数名称（价格待实时更新）
        m_indices = {
            { QStringLiteral("上证指数"), QStringLiteral("--"), QStringLiteral("--"), QStringLiteral("--"), CLR_TXT_Normal },
            { QStringLiteral("深证成指"), QStringLiteral("--"), QStringLiteral("--"), QStringLiteral("--"), CLR_TXT_Normal },
            { QStringLiteral("创业板指"), QStringLiteral("--"), QStringLiteral("--"), QStringLiteral("--"), CLR_TXT_Normal },
            { QStringLiteral("沪深300"),  QStringLiteral("--"), QStringLiteral("--"), QStringLiteral("--"), CLR_TXT_Normal },
            { QStringLiteral("科创50"),   QStringLiteral("--"), QStringLiteral("--"), QStringLiteral("--"), CLR_TXT_Normal },
        };

        m_nIndexTimerID = startTimer(3000);
        m_indexAnim.setDuration(400);
        m_indexAnim.setEasingCurve(QEasingCurve::OutCubic);
        QObject::connect(&m_indexAnim, &QVariantAnimation::valueChanged, [this](const QVariant& v) {
            m_indexOffset = v.toReal();
            update();
        });
        QObject::connect(&m_indexAnim, &QVariantAnimation::finished, [this]() {
            if (!m_indices.isEmpty())
                m_nCurIndex = (m_nCurIndex + 1) % m_indices.size();
            m_indexOffset = 0.0;
            update();
        });

        m_nScrollTimerID = -1;  // 按需启动: 仅当自选内容宽度 > 可见宽度时才滚动

        // 时钟定时器 (1s, 仅刷新时钟显示)
        m_nClockTimerID = startTimer(1000);

        // 消息内容轮播（每 4s 切换一条）
        m_nMsgTimerID = startTimer(4000);

        // ── 订阅指数实时价格 ──
        refreshIndices();
        m_indexPriceConn = tkd::CQuotePriceCenter::instance()->connectPriceChanged(
            m_indexKeys, [this](const std::vector<tks::CStockInstrumentPricePtr>&) {
                QPointer<CStatusBarManager> pThis(this);
                QMetaObject::invokeMethod(this, [pThis]() {
                    if (!pThis || !pThis->isVisible()) return;
                    pThis->m_bPriceDirty = true;
                    pThis->ensureRefreshTimer();
                }, Qt::QueuedConnection);
            });

        // ── 订阅自选股列表变更 + 实时价格 ──
        refreshWatchlist();
        m_watchlistChangedConn = tkd::CWatchlistManager::instance()->connectChanged([this]() {
            QPointer<CStatusBarManager> pThis(this);
            QMetaObject::invokeMethod(this, [pThis]() {
                if (!pThis || !pThis->isVisible()) return;
                pThis->refreshWatchlist();
                // 重新订阅自选股价格
                pThis->m_watchlistPriceConn = tkd::CQuotePriceCenter::instance()->connectPriceChanged(
                    tkd::CWatchlistManager::instance()->getWatchlist(),
                    [pThis](const std::vector<tks::CStockInstrumentPricePtr>&) {
                        QPointer<CStatusBarManager> pInner(pThis);
                        QMetaObject::invokeMethod(pThis, [pInner]() {
                            if (!pInner || !pInner->isVisible()) return;
                            pInner->m_bPriceDirty = true;
                            pInner->ensureRefreshTimer();
                        }, Qt::QueuedConnection);
                    });
            }, Qt::QueuedConnection);
        });

        // 初始订阅自选股价格
        m_watchlistPriceConn = tkd::CQuotePriceCenter::instance()->connectPriceChanged(
            tkd::CWatchlistManager::instance()->getWatchlist(),
            [this](const std::vector<tks::CStockInstrumentPricePtr>&) {
                QPointer<CStatusBarManager> pThis(this);
                QMetaObject::invokeMethod(this, [pThis]() {
                    if (!pThis || !pThis->isVisible()) return;
                    pThis->m_bPriceDirty = true;
                    pThis->ensureRefreshTimer();
                }, Qt::QueuedConnection);
            });

        // 行情连接状态: 由 net 层信号驱动, 不轮询
        QPointer<CStatusBarManager> pThis(this);
        tksc::CClientManager::instance()->onQuoteConnChanged([pThis]() {
            QMetaObject::invokeMethod(pThis, [pThis]() {
                if (pThis) pThis->updateQuoteConnState();
            }, Qt::QueuedConnection);
        });
        // 初始状态评估
        updateQuoteConnState();

        // ── 期货指数 ──
        m_bFutureDomain = false;
        m_stockIndices = m_indices;  // 备份股票指数

        // 订阅期货价格变更 (仅当变更价格包含状态栏显示的指数合约时才唤醒 GUI)
        m_futurePriceConn = tkd::CQuotePriceCenter::instance()->connectFuturePriceChanged(
            [this](const std::vector<tks::CFutureInstrumentPricePtr>& prices) {
                // 快照 keySet (短暂加锁, 避免 strand 线程与主线程 rebuildFutureIndexKeys 竞争)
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
                QPointer<CStatusBarManager> pThis(this);
                QMetaObject::invokeMethod(this, [pThis]() {
                    if (!pThis || !pThis->isVisible()) return;
                    pThis->m_bPriceDirty = true;
                    pThis->ensureRefreshTimer();
                }, Qt::QueuedConnection);
            });

        // 期货合约加载后重建主力合约 keys
        m_futureInstrumentsConn = tkd::CInstrumentCenter::instance()->connectFutureInstrumentsChanged(
            [this]() {
                QPointer<CStatusBarManager> pThis(this);
                QMetaObject::invokeMethod(this, [pThis]() {
                    if (!pThis) return;
                    pThis->rebuildFutureIndexKeys();
                    if (pThis->m_bFutureDomain)
                        pThis->refreshFutureIndices();
                }, Qt::QueuedConnection);
            });
        rebuildFutureIndexKeys();

        // 域切换: 股票 ↔ 期货
        m_securityDomainConn = tksc::CClientManager::instance()->connectSecurityDomainChanged(
            [this]() {
                QPointer<CStatusBarManager> pThis(this);
                QMetaObject::invokeMethod(this, [pThis]() {
                    if (!pThis) return;
                    bool bFuture = false;  // 状态栏始终展示股票指数, 不切换期货指数
                    if (bFuture == pThis->m_bFutureDomain) return;
                    pThis->m_bFutureDomain = bFuture;
                    if (bFuture)
                    {
                        pThis->m_indices = pThis->m_futureIndices;
                        if (pThis->m_nCurIndex >= pThis->m_indices.size())
                            pThis->m_nCurIndex = 0;
                    }
                    else
                    {
                        pThis->m_indices = pThis->m_stockIndices;
                        if (pThis->m_nCurIndex >= pThis->m_indices.size())
                            pThis->m_nCurIndex = 0;
                    }
                    pThis->update();
                }, Qt::QueuedConnection);
            });
    }

    CStatusBarManager::~CStatusBarManager()
    {
        if (m_nIndexTimerID >= 0) killTimer(m_nIndexTimerID);
        if (m_nScrollTimerID >= 0) killTimer(m_nScrollTimerID);
        if (m_nMsgTimerID >= 0) killTimer(m_nMsgTimerID);
        if (m_nClockTimerID >= 0) killTimer(m_nClockTimerID);
        if (m_nRefreshTimerID >= 0) killTimer(m_nRefreshTimerID);
    }

    void CStatusBarManager::setQuoteConnState(EQuoteConnState eState)
    {
        if (m_eQuoteConnState == eState)
            return;
        m_eQuoteConnState = eState;
        update();
    }

    void CStatusBarManager::updateQuoteConnState()
    {
        tksc::CClientManager* pMgr = tksc::CClientManager::instance();
        bool bNormal = pMgr->isNormalQuoteConnected();
        bool bCentralConfigured = (pMgr->activeCentralizedIndex() >= 0);
        bool bCentral = bCentralConfigured && pMgr->isCentralizedQuoteConnected();

        EQuoteConnState eState;
        if (bNormal && (!bCentralConfigured || bCentral))
            eState = QUOTE_ONLINE;
        else if (bNormal || bCentral)
            eState = QUOTE_PARTIAL;
        else
            eState = QUOTE_OFFLINE;
        setQuoteConnState(eState);
    }

    void CStatusBarManager::refreshIndices()
    {
        tkd::CQuotePriceCenter* pPrice = tkd::CQuotePriceCenter::instance();
        if (!pPrice) return;

        for (size_t i = 0; i < m_indexKeys.size() && i < (size_t)m_indices.size(); ++i)
        {
            tks::CStockInstrumentPricePtr ptrPrice = pPrice->getPrice(m_indexKeys[i]);
            if (!ptrPrice || tku::isLessEqual(ptrPrice->m_dLastPrice, 0.0))
                continue;

            r_int32 nDecimals = priceDecimals(ptrPrice->m_stock.m_uSecurityID);
            m_indices[(r_int32)i].value = QString::number(ptrPrice->m_dLastPrice, 'f', nDecimals);
            double dUpDown = ptrPrice->m_dUpDown;
            m_indices[(r_int32)i].colorID = tku::isGreater(dUpDown, 0.0) ? CLR_Price_Up
                                   : tku::isLess(dUpDown, 0.0)  ? CLR_Price_Down
                                  : CLR_TXT_Normal;
            m_indices[(r_int32)i].change = (tku::isGreater(dUpDown, 0.0) ? "+" : "") + QString::number(dUpDown, 'f', nDecimals);
            m_indices[(r_int32)i].changePct = QString::number(ptrPrice->m_dUpDownRate, 'f', 2) + "%";
        }
        update();
    }

    void CStatusBarManager::rebuildFutureIndexKeys()
    {
        m_futureIndexKeys.clear();
        m_futureIndices.clear();

        // 从 CInstrumentCenter 获取主力合约
        boost::shared_ptr<const unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr> > pFutures =
            tkd::CInstrumentCenter::instance()->getFutureInstruments();
        if (!pFutures || pFutures->empty())
            return;

        // 按交易所分组, 每个交易所取一个代表合约
        // 优先取 m_nMainContract == 1 的主力合约; 若无主力标记, 取该交易所第一个合约
        unordered_map<string, tks::CFutureInstrumentDetailPtr> mainByExchange;
        unordered_map<string, tks::CFutureInstrumentDetailPtr> fallbackByExchange;
        for (const auto& entry : *pFutures)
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

        // 合并: 有主力则用主力, 否则用 fallback
        std::unordered_set<r_uint64> localKeySet;
        for (const auto& mp : mainByExchange)
        {
            const tks::CFutureInstrumentDetailPtr& ptrIns = mp.second;
            if (!ptrIns) continue;
            r_uint64 uKey = tku::hash(ptrIns->m_stock.m_strExchangeID +
                                       ptrIns->m_stock.m_strInstrumentID);
            m_futureIndexKeys.push_back(uKey);
            localKeySet.insert(uKey);
            m_futureIndices.append({
                tkb::sToTr(ptrIns->m_stock.m_strInstrumentName),
                QStringLiteral("--"), QStringLiteral("--"), QStringLiteral("--"), CLR_TXT_Normal
            });
        }
        for (const auto& mp : fallbackByExchange)
        {
            if (mainByExchange.find(mp.first) != mainByExchange.end())
                continue;  // 该交易所已有主力合约
            const tks::CFutureInstrumentDetailPtr& ptrIns = mp.second;
            if (!ptrIns) continue;
            r_uint64 uKey = tku::hash(ptrIns->m_stock.m_strExchangeID +
                                       ptrIns->m_stock.m_strInstrumentID);
            m_futureIndexKeys.push_back(uKey);
            localKeySet.insert(uKey);
            m_futureIndices.append({
                tkb::sToTr(ptrIns->m_stock.m_strInstrumentName),
                QStringLiteral("--"), QStringLiteral("--"), QStringLiteral("--"), CLR_TXT_Normal
            });
        }

        // 短暂加锁, 整体替换 keySet (strand 线程在此期间阻塞, swap 完即释放)
        {
            std::lock_guard<std::mutex> lock(m_futureIndexKeySetMutex);
            m_futureIndexKeySet = std::move(localKeySet);
        }
    }

    void CStatusBarManager::refreshFutureIndices()
    {
        if (m_futureIndexKeys.empty())
            return;

        tkd::CQuotePriceCenter* pPrice = tkd::CQuotePriceCenter::instance();
        if (!pPrice) return;

        for (size_t i = 0; i < m_futureIndexKeys.size() && i < (size_t)m_futureIndices.size(); ++i)
        {
            tks::CFutureInstrumentPricePtr ptrPrice = pPrice->getFuturePrice(m_futureIndexKeys[i]);
            if (!ptrPrice || tku::isLessEqual(ptrPrice->m_dLastPrice, 0.0))
                continue;

            r_int32 nDecimals = 2;  // 期货默认2位小数
            m_futureIndices[(r_int32)i].value = QString::number(ptrPrice->m_dLastPrice, 'f', nDecimals);
            double dUpDown = ptrPrice->m_dUpDown;
            m_futureIndices[(r_int32)i].colorID = tku::isGreater(dUpDown, 0.0) ? CLR_Price_Up
                                   : tku::isLess(dUpDown, 0.0)  ? CLR_Price_Down
                                  : CLR_TXT_Normal;
            m_futureIndices[(r_int32)i].change = (tku::isGreater(dUpDown, 0.0) ? "+" : "") + QString::number(dUpDown, 'f', nDecimals);
            m_futureIndices[(r_int32)i].changePct = QString::number(ptrPrice->m_dUpDownRate, 'f', 2) + "%";
        }

        // 如果当前在期货域, 同步到 m_indices
        if (m_bFutureDomain)
        {
            m_indices = m_futureIndices;
            if (m_nCurIndex >= m_indices.size())
                m_nCurIndex = 0;
        }
        update();
    }

    void CStatusBarManager::refreshWatchlist()
    {
        std::vector<r_uint64> watchKeys = tkd::CWatchlistManager::instance()->getWatchlist();
        tkd::CQuotePriceCenter* pPrice = tkd::CQuotePriceCenter::instance();
        tkd::CInstrumentCenter* pIns = tkd::CInstrumentCenter::instance();

        m_watchlist.clear();
        for (size_t i = 0; i < watchKeys.size(); ++i)
        {
            tks::CStockInstrumentDetailPtr ptrIns = pIns ? pIns->getInstrument(watchKeys[i]) : nullptr;
            if (!ptrIns) continue;

            WatchItem item;
            item.name = tkb::sToTr(ptrIns->m_stock.m_strInstrumentName);

            tks::CStockInstrumentPricePtr ptrPrice = pPrice ? pPrice->getPrice(watchKeys[i]) : nullptr;
            if (ptrPrice && tku::isGreaterThanZero(ptrPrice->m_dLastPrice))
            {
                r_int32 nDecimals = priceDecimals(ptrPrice->m_stock.m_uSecurityID);
                item.price = QString::number(ptrPrice->m_dLastPrice, 'f', nDecimals);
                double dUpDown = ptrPrice->m_dUpDown;
                item.colorID = tku::isGreater(dUpDown, 0.0) ? CLR_Price_Up
                             : tku::isLess(dUpDown, 0.0)  ? CLR_Price_Down
                             : CLR_TXT_Normal;
                item.change = (tku::isGreater(dUpDown, 0.0) ? "+" : "") + QString::number(dUpDown, 'f', nDecimals);
                item.changePct = QString::number(ptrPrice->m_dUpDownRate, 'f', 2) + "%";
            }
            else
            {
                item.price = QStringLiteral("--");
                item.change = QStringLiteral("--");
                item.changePct = QStringLiteral("--");
                item.colorID = CLR_TXT_Normal;
            }
            // 缓存各字段宽度, 供 paintEvent 复用 (避免每次绘制重复计算)
            item.nameW      = m_fmLabel.horizontalAdvance(item.name);
            item.priceW     = m_fmValue.horizontalAdvance(item.price);
            item.changeW    = m_fmValue.horizontalAdvance(item.change);
            item.changePctW = m_fmValue.horizontalAdvance(item.changePct);
            m_watchlist.append(item);
        }
        update();
    }

    void CStatusBarManager::addMessage(const QString& text, r_int32 severity, r_int32 category)
    {
        NotificationItem item;
        item.text = text;
        item.time = QDateTime::currentDateTime();
        item.severity = severity;
        item.category = category;
        m_notifications.append(item);
        // 保留最近 500 条
        while (m_notifications.size() > 500)
            m_notifications.removeFirst();
        ++m_nUnread;
        // 新消息立即展示
        m_nCurMsg = m_notifications.size() - 1;
        update();
    }

    void CStatusBarManager::markAllRead()
    {
        if (m_nUnread == 0)
            return;
        m_nUnread = 0;
        update();
    }

    void CStatusBarManager::clearMessages()
    {
        m_notifications.clear();
        m_nUnread = 0;
        update();
    }

    void CStatusBarManager::ensureRefreshTimer()
    {
        if (m_nRefreshTimerID < 0)
            m_nRefreshTimerID = startTimer(1000);
    }

    void CStatusBarManager::ensureScrollTimer(bool bNeedScroll)
    {
        if (bNeedScroll && m_nScrollTimerID < 0)
            m_nScrollTimerID = startTimer(50);  // 20fps: 平衡滚动流畅度与 CPU 开销 (原 30ms/33fps 过重)
        else if (!bNeedScroll && m_nScrollTimerID >= 0)
        {
            killTimer(m_nScrollTimerID);
            m_nScrollTimerID = -1;
        }
    }

    void CStatusBarManager::onPriceRefreshTick()
    {
        if (m_bPriceDirty)
        {
            m_bPriceDirty = false;
            if (m_bFutureDomain)
                refreshFutureIndices();
            else
                refreshIndices();      // 内部调用 update()
            refreshWatchlist();    // 内部调用 update()
        }
        else
        {
            // 无脏数据, 停止刷新定时器 (下次价格回调会重新启动)
            if (m_nRefreshTimerID >= 0)
            {
                killTimer(m_nRefreshTimerID);
                m_nRefreshTimerID = -1;
            }
        }
    }

    void CStatusBarManager::timerEvent(QTimerEvent* e)
    {
        r_int32 nID = e->timerId();
        if (nID == m_nIndexTimerID)
        {
            m_indexAnim.stop();
            m_indexOffset = 0.0;
            m_indexAnim.setStartValue(0.0);
            m_indexAnim.setEndValue(1.0);
            m_indexAnim.start();
        }
        else if (nID == m_nScrollTimerID)
        {
            m_nScrollOffset -= 1;
            update();
        }
        else if (nID == m_nMsgTimerID)
        {
            // 轮播下一条消息, 仅刷新消息区域
            if (!m_notifications.isEmpty())
            {
                m_nCurMsg = (m_nCurMsg + 1) % m_notifications.size();
                update(QRect(0, 0, width() * 2 / 3, height()));
            }
        }
        else if (nID == m_nClockTimerID)
        {
            // 仅刷新时钟区域, 避免全量重绘
            QString qsTime = QDateTime::currentDateTime().toString("HH:mm:ss");
            r_int32 nClockW = m_fmLabel.horizontalAdvance(qsTime);
            r_int32 nClockX = width() - nClockW - 12;
            update(QRect(nClockX - 20, 0, nClockW + 40, height()));
        }
        else if (nID == m_nRefreshTimerID)
        {
            onPriceRefreshTick();
        }
    }

    r_int32 CStatusBarManager::drawStatusText(QPainter& p, r_int32 x, const QString& label,
                                          const QString& statusText, const QColor& statClr, QRect* pRect)
    {
        // 简洁样式：标签(亮灰) + 中点 + 状态文字着色，常规字重
        QFont fontLabel = TK_FNT(tkb::FNT_StatusBar);
        const QFontMetrics& fmL = m_fmLabel;

        r_int32 baseline = (height() + fmL.ascent() - fmL.descent()) / 2;
        r_int32 gap = 12;
        r_int32 labelW = fmL.horizontalAdvance(label);
        r_int32 statW  = fmL.horizontalAdvance(statusText);

        QColor txtClr  = TK_CLR(CLR_TXT_Normal);

        // 标签（主题文字色）
        p.setFont(fontLabel);
        p.setPen(txtClr);
        p.drawText(x, baseline, label);

        // 中间分隔点（Ø4）
        r_int32 dotX = x + labelW + gap / 2 - 2;
        r_int32 dotY = height() / 2 - 2;
        p.setBrush(txtClr);
        p.setPen(Qt::NoPen);
        p.drawEllipse(dotX, dotY, 4, 4);

        // 状态（彩色，常规字重——颜色本身即强调）
        p.setFont(fontLabel);
        p.setPen(statClr);
        p.drawText(x + labelW + gap, baseline, statusText);

        r_int32 totalW = labelW + gap + statW;
        if (pRect) *pRect = QRect(x, 0, totalW, height());
        return totalW;
    }

    void CStatusBarManager::paintEvent(QPaintEvent* e)
    {
        Q_UNUSED(e);
        QPainter p(this);
        p.setRenderHints(QPainter::TextAntialiasing | QPainter::Antialiasing);

        // 背景
        p.fillRect(rect(), TK_CLR(CLR_StatusBar_Base));

        // 顶部分隔线
        p.setPen(QPen(SB_VLINE, 1));
        p.drawLine(0, 0, width(), 0);

        // 竖向分隔线
        std::function<void(r_int32)> drawVLine = [&](r_int32 vx) {
            p.setPen(QPen(SB_VLINE, 1));
            p.drawLine(vx, 5, vx, height() - 5);
        };

        // 字体
        QFont fontLabel = TK_FNT(tkb::FNT_StatusBar);
        QFont fontVal   = TK_FNT(tkb::FNT_StatusBarValue);
        const QFontMetrics& fmL = m_fmLabel;
        const QFontMetrics& fmV = m_fmValue;
        p.setFont(fontLabel);

        r_int32 nCenterY = (height() + fmL.ascent() - fmL.descent()) / 2;

        QColor clrText   = TK_CLR(CLR_TXT_Normal);

        // ===== 先算时钟位置（界定自选区右边界） =====
        QString qsTime = QDateTime::currentDateTime().toString("HH:mm:ss");
        r_int32 nClockW = fmL.horizontalAdvance(qsTime);
        r_int32 nClockX = width() - nClockW - 12;
        r_int32 nClockSepX = nClockX - ICON_W - 4;

        r_int32 x = 8;

        // ===== Zone A: 交易状态 =====
        drawZoneIcon(p, x, height() / 2, ICO_TRADE, clrText);
        x += ICON_W;
        QColor tradeClr = m_bTradeConnected ? TK_CLR(CLR_PrimaryNormal) : TK_CLR(CLR_StatusDanger);
        r_int32 pillW = drawStatusText(p, x, QStringLiteral("交易"),
                                   QStringLiteral("已连接"), tradeClr, &m_tradeRect);
        x += pillW + 8;
        drawVLine(x);
        x += 8;

        // ===== Zone B: 行情状态 =====
        drawZoneIcon(p, x, height() / 2, ICO_QUOTE, clrText);
        x += ICON_W;
        QString qsQuoteStatus;
        QColor quoteClr;
        if (m_eQuoteConnState == QUOTE_ONLINE) {
            qsQuoteStatus = QStringLiteral("已连接");
            quoteClr = QColor(0x22, 0xC5, 0x5E);      // 绿色
        } else if (m_eQuoteConnState == QUOTE_PARTIAL) {
            qsQuoteStatus = QStringLiteral("部分连接");
            quoteClr = QColor(0xF5, 0x9E, 0x0B);      // 黄色
        } else {
            qsQuoteStatus = QStringLiteral("未连接");
            quoteClr = QColor(0x94, 0xA3, 0xB8);      // 灰色
        }
        pillW = drawStatusText(p, x, QStringLiteral("行情"), qsQuoteStatus, quoteClr, &m_quoteRect);
        x += pillW + 8;
        drawVLine(x);
        x += 8;

        // ===== Zone C: 消息（轮播内容 + 级别 + 未读数） =====
        {
            const r_int32 MSG_W = 550;
            r_int32 zoneX = x;
            p.setClipRect(zoneX, 0, MSG_W, height());

            // 图标
            drawZoneIcon(p, zoneX + 4, height() / 2, ICO_MSG, clrText);

            r_int32 zx = zoneX + 4 + ICON_W;
            if (!m_notifications.isEmpty())
            {
                const NotificationItem& msg = m_notifications[m_nCurMsg % m_notifications.size()];
                QString qsCatText;
                QColor catClr = clrText;
                switch (msg.category)
                {
                case tksc::MSG_CAT_INIT:   qsCatText = QStringLiteral("初始化"); break;
                case tksc::MSG_CAT_QUOTE:  qsCatText = QStringLiteral("行情");   catClr = TK_CLR(CLR_PrimaryNormal); break;
                case tksc::MSG_CAT_TRADE:  qsCatText = QStringLiteral("交易");   catClr = TK_CLR(CLR_PrimaryNormal); break;
                case tksc::MSG_CAT_SYSTEM: qsCatText = QStringLiteral("系统");   break;
                default:                   qsCatText = QStringLiteral("提示");   break;
                }
                if (msg.severity == NOTIF_SEVERITY_ERROR)      catClr = TK_CLR(CLR_StatusDanger);
                else if (msg.severity == NOTIF_SEVERITY_WARN)  catClr = TK_CLR(CLR_PrimaryNormal);

                // 分类标签（着色）
                p.setFont(fontLabel);
                p.setPen(catClr);
                p.drawText(zx, nCenterY, qsCatText);
                zx += fmL.horizontalAdvance(qsCatText) + 8;

                // 消息正文（超出宽度省略）
                r_int32 badgeSpace = (m_nUnread > 0 ? 24 : 0) + 8;
                r_int32 textMaxW = (zoneX + MSG_W - badgeSpace) - zx;
                if (textMaxW > 20)
                {
                    QString qsMsgText = fmL.elidedText(msg.text, Qt::ElideRight, textMaxW);
                    p.setPen(clrText);
                    p.drawText(zx, nCenterY, qsMsgText);
                }
            }
            else
            {
                p.setFont(fontLabel);
                p.setPen(clrText);
                p.drawText(zx, nCenterY, QStringLiteral("暂无消息"));
            }

            // 未读角标（区内右对齐）
            if (m_nUnread > 0)
            {
                QString qsCntStr = m_nUnread > 99 ? QStringLiteral("99+")
                                                : QString::number(m_nUnread);
                p.setFont(fontVal);
                QFontMetrics fmB(fontVal);
                r_int32 cntW = fmB.horizontalAdvance(qsCntStr);
                r_int32 bdW = qMax(14, cntW + 8);
                r_int32 bdH = 14;
                r_int32 bdX = zoneX + MSG_W - bdW - 8;
                r_int32 bdY = (height() - bdH) / 2;

                p.setBrush(TK_CLR(CLR_StatusDanger));
                p.setPen(Qt::NoPen);
                p.drawRoundedRect(QRectF(bdX, bdY, bdW, bdH), bdH / 2.0, bdH / 2.0);
                p.setPen(QColor(255, 255, 255));
                p.drawText(QRect(bdX, bdY, bdW, bdH), Qt::AlignCenter, qsCntStr);
            }
            p.setClipping(false);

            // 整个消息区可点击
            m_bellRect = QRect(zoneX, 0, MSG_W, height());
            x = zoneX + MSG_W;
        }
        drawVLine(x);
        x += 8;

        // ===== Zone D: 指数竖向轮播（固定 LEFT_W px） =====
        r_int32 nLeftX = x;
        r_int32 nLeftW = LEFT_W;
        m_indexZoneRect = QRect(nLeftX, 0, nLeftW, height());

        p.setClipRect(nLeftX, 0, nLeftW, height());

        // 先画图标，再裁剪内容区排除图标区域
        drawZoneIcon(p, nLeftX + 4, height() / 2, ICO_INDEX, clrText);
        r_int32 nIndexContentX = nLeftX + 4 + ICON_W;
        p.setClipRect(nIndexContentX, 0, nLeftW - 4 - ICON_W, height());

        r_int32 nCurIdx = m_nCurIndex;
        if (m_indices.isEmpty())
        {
            p.setClipping(false);
            drawVLine(nLeftX + nLeftW);
            // 跳到 Zone E
        }
        else
        {
        r_int32 nNextIdx = (m_nCurIndex + 1) % m_indices.size();
        const IndexItem& curItem = m_indices[nCurIdx];
        const IndexItem& nextItem = m_indices[nNextIdx];

        r_int32 nSlideH = height();
        r_int32 curOffsetY = static_cast<r_int32>(-m_indexOffset * nSlideH);
        r_int32 nextOffsetY = static_cast<r_int32>((1.0 - m_indexOffset) * nSlideH);

        std::function<void(const IndexItem&, r_int32)> drawIndexItem = [&](const IndexItem& item, r_int32 yOffset)
        {
            r_int32 y = nCenterY + yOffset;
            if (y < -fmL.ascent() || y > height() + fmL.descent())
                return;

            r_int32 ix = nIndexContentX;
            // 指数名
            p.setFont(fontLabel);
            p.setPen(clrText);
            p.drawText(ix, y, item.name);
            ix += fmL.horizontalAdvance(item.name) + 16;

            // 数值（带涨跌色）
            p.setFont(fontVal);
            QFontMetrics fmVB(fontVal);
            QColor clrVal = TK_CLR(item.colorID);
            p.setPen(clrVal);
            p.drawText(ix, y, item.value);
            ix += fmVB.horizontalAdvance(item.value) + 12;

            // 涨跌额（带涨跌色）
            p.setPen(clrVal);
            p.drawText(ix, y, item.change);
            ix += fmVB.horizontalAdvance(item.change) + 12;
            p.setFont(fontLabel);

            // 涨跌幅
            p.setFont(fontVal);
            p.setPen(clrVal);
            p.drawText(ix, y, item.changePct);
            p.setFont(fontLabel);
        };

        drawIndexItem(curItem, curOffsetY);
        if (m_indexOffset > 0.01)
            drawIndexItem(nextItem, nextOffsetY);

        p.setClipping(false);
        }  // end else (m_indices not empty)

        drawVLine(nLeftX + nLeftW);

        // ===== Zone E: 自选股横向滚动 =====
        r_int32 nMidX = nLeftX + nLeftW + 1;
        r_int32 nMidW = nClockSepX - nMidX - 1;
        m_watchZoneRect = QRect(nMidX, 0, nMidW, height());
        if (nMidW > 0)
        {
            p.setClipRect(nMidX, 0, nMidW, height());

            r_int32 nPad = 12;
            r_int32 nSep = 28;

            // 单轮总宽度（名称用 fmL，价格/涨跌/涨跌幅用 fmV）
            r_int32 nTotalW = 0;
            for (r_int32 i = 0; i < m_watchlist.size(); ++i)
            {
                const WatchItem& w = m_watchlist[i];
                nTotalW += w.nameW + 12;
                nTotalW += w.priceW + 12;
                nTotalW += w.changeW + 12;
                nTotalW += w.changePctW;
                nTotalW += nSep;
            }

            if (nTotalW > 0)
            {
                // 内容能放下时不滚动, 居中显示一轮即可
                if (nTotalW + nPad * 2 <= nMidW)
                {
                    ensureScrollTimer(false);
                    r_int32 wx = nMidX + (nMidW - nTotalW) / 2;
                    r_int32 wy = nCenterY;
                    for (r_int32 i = 0; i < m_watchlist.size(); ++i)
                    {
                        const WatchItem& w = m_watchlist[i];
                        p.setFont(fontLabel);
                        p.setPen(clrText);
                        p.drawText(wx, wy, w.name);
                        wx += w.nameW + 12;
                        p.setFont(fontVal);
                        QColor clrVal = TK_CLR(w.colorID);
                        p.setPen(clrVal);
                        p.drawText(wx, wy, w.price);
                        wx += w.priceW + 12;
                        p.setPen(clrVal);
                        p.drawText(wx, wy, w.change);
                        wx += w.changeW + 12;
                        p.setPen(clrVal);
                        p.drawText(wx, wy, w.changePct);
                        wx += w.changePctW + nSep;
                    }
                }
                else
                {
                    // 内容放不下, 两轮滚动 (第二轮在第一轮走完后才进入可见区)
                    ensureScrollTimer(true);
                    r_int32 nMod = m_nScrollOffset % nTotalW;
                    if (nMod >= 0) nMod -= nTotalW;
                    m_nScrollOffset = nMod;

                    for (r_int32 nRound = 0; nRound < 2; ++nRound)
                    {
                        r_int32 wx = nMidX + nPad + m_nScrollOffset + nRound * nTotalW;
                        r_int32 wy = nCenterY;

                        for (r_int32 i = 0; i < m_watchlist.size(); ++i)
                        {
                            const WatchItem& w = m_watchlist[i];
                            p.setFont(fontLabel);
                            p.setPen(clrText);
                            p.drawText(wx, wy, w.name);
                            wx += w.nameW + 12;
                            p.setFont(fontVal);
                            QColor clrVal = TK_CLR(w.colorID);
                            p.setPen(clrVal);
                            p.drawText(wx, wy, w.price);
                            wx += w.priceW + 12;
                            p.setPen(clrVal);
                            p.drawText(wx, wy, w.change);
                            wx += w.changeW + 12;
                            p.setPen(clrVal);
                            p.drawText(wx, wy, w.changePct);
                            wx += w.changePctW + nSep;
                        }
                    }
                }
            }
            else
            {
                // 无自选内容, 停止滚动定时器
                ensureScrollTimer(false);
            }
            p.setClipping(false);
        }

        // ===== Zone F: 时钟 =====
        drawVLine(nClockSepX);
        drawZoneIcon(p, nClockSepX + 4, height() / 2, ICO_CLOCK, clrText);
        p.setFont(fontLabel);
        p.setPen(clrText);
        p.drawText(nClockX, nCenterY, qsTime);
    }

    void CStatusBarManager::enterEvent(QEnterEvent* e)
    {
        setCursor(Qt::PointingHandCursor);
        tkb::CWidget::enterEvent(e);
    }

    void CStatusBarManager::mousePressEvent(QMouseEvent* e)
    {
        if (e->button() == Qt::LeftButton)
        {
            if (m_indexZoneRect.contains(e->pos()))
            {
                deliverEvent(tkb::EVT_STATUSBAR_INDEX_CLICK);
                return;
            }
            if (m_watchZoneRect.contains(e->pos()))
            {
                deliverEvent(tkb::EVT_STATUSBAR_WATCHLIST_CLICK);
                return;
            }
            if (m_tradeRect.contains(e->pos()))
            {
                editTradeAddress();
                return;
            }
            if (m_quoteRect.contains(e->pos()))
            {
                editQuoteAddress();
                return;
            }
        }

        if (e->button() == Qt::LeftButton && m_bellRect.contains(e->pos()))
        {
            CMessageDialog dlg(this);
            dlg.setNotifications(m_notifications);
            dlg.exec();
            markAllRead();
            return;
        }

        tkb::CWidget::mousePressEvent(e);
    }

    void CStatusBarManager::editQuoteAddress()
    {
        CQuoteConfigDialog dlg(this);
        if (dlg.exec() == QDialog::Accepted)
        {
            // 显示普通+集中两路地址（同时连接）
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
            addMessage(QStringLiteral("行情源：%1").arg(qsMsg), NOTIF_SEVERITY_INFO, tksc::MSG_CAT_QUOTE);
        }
    }

    void CStatusBarManager::editTradeAddress()
    {
        QMessageBox::information(this, QStringLiteral("交易服务"),
            QStringLiteral("交易服务尚未实现（Mock），暂不支持修改地址。"));
    }
}
