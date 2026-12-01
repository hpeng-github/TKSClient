#include "CStatusBarManager.h"
#include "CQuoteConfigDialog.h"
#include <UiResource/CThemeManager.h>
#include <Client/ClientManager/CClientManager.h>
#include <DataCenter/CQuotePriceCenter.h>
#include <DataCenter/CInstrumentCenter.h>
#include <DataCenter/CWatchlistManager.h>
#include <utils/Func/strings.h>
#include <utils/Func/CMathex.h>
#include <quoter/QuoteMeta.h>
#include <QPainter>
#include <QDateTime>
#include <QMenu>
#include <QAction>
#include <QMouseEvent>
#include <QEnterEvent>
#include <QPixmap>
#include <QPainterPath>
#include <QMessageBox>
#include <QStringList>
#include <QPointer>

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
    static void drawZoneIcon(QPainter& p, int x, int cy, EZoneIcon eIcon, const QColor& color)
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
                for (int i = 0; i < 10; ++i)
                {
                    qreal r = (i % 2 == 0) ? r1 : r2;
                    qreal a = 3.14159265 / 5.0 * i - 3.14159265 / 2.0;
                    star << QPoint(int(cx + r * std::cos(a)), int(cyc + r * std::sin(a)));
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

    static const int ICON_W = 16;  // 图标占位宽度（12px 图标 + 4px 间距）

    CStatusBarManager::CStatusBarManager(QWidget* parent)
        : tkb::CWidget("status_bar", parent)
        , m_nCurIndex(0)
        , m_nIndexTimerId(-1)
        , m_indexOffset(0.0)
        , m_nScrollOffset(0)
        , m_nScrollTimerId(-1)
        , m_bTradeConnected(true)   // Mock：交易客户端未实现，恒显示已连接
        , m_eQuoteConnState(QUOTE_OFFLINE)
        , m_nUnread(0)
        , m_nCurMsg(0)
        , m_nMsgTimerId(-1)
        , m_fmLabel(TK_FNT(tkb::FNT_StatusBar))
        , m_fmValue(TK_FNT(tkb::FNT_StatusBarValue))
    {
        setFixedHeight(34);
        setBackgroundColor(tkb::CLR_TitleBar_Base);
        setCursor(Qt::PointingHandCursor);
        setCursorShape(Qt::PointingHandCursor);  // 让 CWidget::mouseMoveEvent 用此光标，避免闪烁
        setMouseTracking(true);

        // 指数 stock keys（上证/深证成指/创业板指/沪深300/科创50）
        m_indexKeys = {
            tku::hash(string("SH") + "000001"),  // 上证指数
            tku::hash(string("SZ") + "399001"),  // 深证成指
            tku::hash(string("SZ") + "399006"),  // 创业板指
            tku::hash(string("SH") + "000300"),  // 沪深300
            tku::hash(string("SH") + "000688"),  // 科创50
        };

        // 初始填充指数名称（价格待实时更新）
        m_indices = {
            { QStringLiteral("上证指数"), QStringLiteral("--"), QStringLiteral("--"), QStringLiteral("--"), CLR_TXT_Normal },
            { QStringLiteral("深证成指"), QStringLiteral("--"), QStringLiteral("--"), QStringLiteral("--"), CLR_TXT_Normal },
            { QStringLiteral("创业板指"), QStringLiteral("--"), QStringLiteral("--"), QStringLiteral("--"), CLR_TXT_Normal },
            { QStringLiteral("沪深300"),  QStringLiteral("--"), QStringLiteral("--"), QStringLiteral("--"), CLR_TXT_Normal },
            { QStringLiteral("科创50"),   QStringLiteral("--"), QStringLiteral("--"), QStringLiteral("--"), CLR_TXT_Normal },
        };

        m_nIndexTimerId = startTimer(3000);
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

        m_nScrollTimerId = -1;  // 按需启动: 仅当自选内容宽度 > 可见宽度时才滚动

        // 时钟定时器 (1s, 仅刷新时钟显示)
        m_nClockTimerId = startTimer(1000);

        // 消息内容轮播（每 4s 切换一条）
        m_nMsgTimerId = startTimer(4000);

        // ── 订阅指数实时价格 ──
        refreshIndices();
        m_indexPriceConn = tkd::CQuotePriceCenter::instance()->connectPriceChanged(
            m_indexKeys, [this](const std::vector<tks::CInstrumentPricePtr>&) {
                QPointer<CStatusBarManager> pThis(this);
                QMetaObject::invokeMethod(this, [pThis]() {
                    if (pThis) pThis->refreshIndices();
                }, Qt::QueuedConnection);
            });

        // ── 订阅自选股列表变更 + 实时价格 ──
        refreshWatchlist();
        m_watchlistChangedConn = tkd::CWatchlistManager::instance()->connectChanged([this]() {
            QPointer<CStatusBarManager> pThis(this);
            QMetaObject::invokeMethod(this, [pThis]() {
                if (pThis)
                {
                    pThis->refreshWatchlist();
                    // 重新订阅自选股价格
                    pThis->m_watchlistPriceConn = tkd::CQuotePriceCenter::instance()->connectPriceChanged(
                        tkd::CWatchlistManager::instance()->getWatchlist(),
                        [pThis](const std::vector<tks::CInstrumentPricePtr>&) {
                            QPointer<CStatusBarManager> pInner(pThis);
                            QMetaObject::invokeMethod(pThis, [pInner]() {
                                if (pInner) pInner->refreshWatchlist();
                            }, Qt::QueuedConnection);
                        });
                }
            }, Qt::QueuedConnection);
        });

        // 初始订阅自选股价格
        m_watchlistPriceConn = tkd::CQuotePriceCenter::instance()->connectPriceChanged(
            tkd::CWatchlistManager::instance()->getWatchlist(),
            [this](const std::vector<tks::CInstrumentPricePtr>&) {
                QPointer<CStatusBarManager> pThis(this);
                QMetaObject::invokeMethod(this, [pThis]() {
                    if (pThis) pThis->refreshWatchlist();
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
    }

    CStatusBarManager::~CStatusBarManager()
    {
        if (m_nIndexTimerId >= 0) killTimer(m_nIndexTimerId);
        if (m_nScrollTimerId >= 0) killTimer(m_nScrollTimerId);
        if (m_nMsgTimerId >= 0) killTimer(m_nMsgTimerId);
        if (m_nClockTimerId >= 0) killTimer(m_nClockTimerId);
        if (m_nRefreshTimerId >= 0) killTimer(m_nRefreshTimerId);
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
            tks::CInstrumentPricePtr ptrPrice = pPrice->getPrice(m_indexKeys[i]);
            if (!ptrPrice || tku::isLessEqual(ptrPrice->m_dLastPrice, 0.0))
                continue;

            int nDecimals = priceDecimals(ptrPrice->m_stock.m_uSecurityID);
            m_indices[(int)i].value = QString::number(ptrPrice->m_dLastPrice, 'f', nDecimals);
            double dUpDown = ptrPrice->m_dUpDown;
            m_indices[(int)i].colorId = tku::isGreater(dUpDown, 0.0) ? CLR_Price_Up
                                   : tku::isLess(dUpDown, 0.0)  ? CLR_Price_Down
                                  : CLR_TXT_Normal;
            m_indices[(int)i].change = (tku::isGreater(dUpDown, 0.0) ? "+" : "") + QString::number(dUpDown, 'f', nDecimals);
            m_indices[(int)i].changePct = QString::number(ptrPrice->m_dUpDownRate, 'f', 2) + "%";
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
            tks::CInstrumentDetailPtr ptrIns = pIns ? pIns->getInstrument(watchKeys[i]) : nullptr;
            if (!ptrIns) continue;

            WatchItem item;
            item.name = tkb::sToTr(ptrIns->m_stock.m_strInstrumentName);

            tks::CInstrumentPricePtr ptrPrice = pPrice ? pPrice->getPrice(watchKeys[i]) : nullptr;
            if (ptrPrice && tku::isGreaterThanZero(ptrPrice->m_dLastPrice))
            {
                int nDecimals = priceDecimals(ptrPrice->m_stock.m_uSecurityID);
                item.price = QString::number(ptrPrice->m_dLastPrice, 'f', nDecimals);
                double dUpDown = ptrPrice->m_dUpDown;
                item.colorId = tku::isGreater(dUpDown, 0.0) ? CLR_Price_Up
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
                item.colorId = CLR_TXT_Normal;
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

    void CStatusBarManager::addMessage(const QString& text, int severity)
    {
        NotificationItem item;
        item.text = text;
        item.time = QDateTime::currentDateTime();
        item.severity = severity;
        m_notifications.append(item);
        // 保留最近 50 条
        while (m_notifications.size() > 50)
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
        if (m_nRefreshTimerId < 0)
            m_nRefreshTimerId = startTimer(1000);
    }

    void CStatusBarManager::ensureScrollTimer(bool bNeedScroll)
    {
        if (bNeedScroll && m_nScrollTimerId < 0)
            m_nScrollTimerId = startTimer(30);
        else if (!bNeedScroll && m_nScrollTimerId >= 0)
        {
            killTimer(m_nScrollTimerId);
            m_nScrollTimerId = -1;
        }
    }

    void CStatusBarManager::onPriceRefreshTick()
    {
        if (m_bPriceDirty)
        {
            m_bPriceDirty = false;
            refreshIndices();      // 内部调用 update()
            refreshWatchlist();    // 内部调用 update()
        }
        else
        {
            // 无脏数据, 停止刷新定时器 (下次价格回调会重新启动)
            if (m_nRefreshTimerId >= 0)
            {
                killTimer(m_nRefreshTimerId);
                m_nRefreshTimerId = -1;
            }
        }
    }

    void CStatusBarManager::timerEvent(QTimerEvent* e)
    {
        int nId = e->timerId();
        if (nId == m_nIndexTimerId)
        {
            m_indexAnim.stop();
            m_indexOffset = 0.0;
            m_indexAnim.setStartValue(0.0);
            m_indexAnim.setEndValue(1.0);
            m_indexAnim.start();
        }
        else if (nId == m_nScrollTimerId)
        {
            m_nScrollOffset -= 1;
            update();
        }
        else if (nId == m_nMsgTimerId)
        {
            // 轮播下一条消息, 仅刷新消息区域
            if (!m_notifications.isEmpty())
            {
                m_nCurMsg = (m_nCurMsg + 1) % m_notifications.size();
                update(QRect(0, 0, width() * 2 / 3, height()));
            }
        }
        else if (nId == m_nClockTimerId)
        {
            // 仅刷新时钟区域, 避免全量重绘
            QString qsTime = QDateTime::currentDateTime().toString("HH:mm:ss");
            int nClockW = m_fmLabel.horizontalAdvance(qsTime);
            int nClockX = width() - nClockW - 12;
            update(QRect(nClockX - 20, 0, nClockW + 40, height()));
        }
        else if (nId == m_nRefreshTimerId)
        {
            onPriceRefreshTick();
        }
    }

    int CStatusBarManager::drawStatusText(QPainter& p, int x, const QString& label,
                                          const QString& statusText, const QColor& statClr, QRect* pRect)
    {
        // 简洁样式：标签(亮灰) + 中点 + 状态文字着色，常规字重
        QFont fontLabel = TK_FNT(tkb::FNT_StatusBar);
        const QFontMetrics& fmL = m_fmLabel;

        int baseline = (height() + fmL.ascent() - fmL.descent()) / 2;
        int gap = 12;
        int labelW = fmL.horizontalAdvance(label);
        int statW  = fmL.horizontalAdvance(statusText);

        QColor txtClr  = TK_CLR(CLR_TXT_Normal);

        // 标签（主题文字色）
        p.setFont(fontLabel);
        p.setPen(txtClr);
        p.drawText(x, baseline, label);

        // 中间分隔点（Ø4）
        int dotX = x + labelW + gap / 2 - 2;
        int dotY = height() / 2 - 2;
        p.setBrush(txtClr);
        p.setPen(Qt::NoPen);
        p.drawEllipse(dotX, dotY, 4, 4);

        // 状态（彩色，常规字重——颜色本身即强调）
        p.setFont(fontLabel);
        p.setPen(statClr);
        p.drawText(x + labelW + gap, baseline, statusText);

        int totalW = labelW + gap + statW;
        if (pRect) *pRect = QRect(x, 0, totalW, height());
        return totalW;
    }

    void CStatusBarManager::paintEvent(QPaintEvent* e)
    {
        Q_UNUSED(e);
        QPainter p(this);
        p.setRenderHints(QPainter::TextAntialiasing | QPainter::Antialiasing);

        // 背景
        p.fillRect(rect(), TK_CLR(CLR_TitleBar_Base));

        // 顶部分隔线
        p.setPen(QPen(SB_VLINE, 1));
        p.drawLine(0, 0, width(), 0);

        // 竖向分隔线
        auto drawVLine = [&](int vx) {
            p.setPen(QPen(SB_VLINE, 1));
            p.drawLine(vx, 5, vx, height() - 5);
        };

        // 字体
        QFont fontLabel = TK_FNT(tkb::FNT_StatusBar);
        QFont fontVal   = TK_FNT(tkb::FNT_StatusBarValue);
        const QFontMetrics& fmL = m_fmLabel;
        const QFontMetrics& fmV = m_fmValue;
        p.setFont(fontLabel);

        int nCenterY = (height() + fmL.ascent() - fmL.descent()) / 2;

        QColor clrText   = TK_CLR(CLR_TXT_Normal);

        // ===== 先算时钟位置（界定自选区右边界） =====
        QString qsTime = QDateTime::currentDateTime().toString("HH:mm:ss");
        int nClockW = fmL.horizontalAdvance(qsTime);
        int nClockX = width() - nClockW - 12;
        int nClockSepX = nClockX - ICON_W - 4;

        int x = 8;

        // ===== Zone A: 交易状态 =====
        drawZoneIcon(p, x, height() / 2, ICO_TRADE, clrText);
        x += ICON_W;
        QColor tradeClr = m_bTradeConnected ? TK_CLR(CLR_PrimaryNormal) : TK_CLR(CLR_StatusDanger);
        int pillW = drawStatusText(p, x, QStringLiteral("交易"),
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
            const int MSG_W = 550;
            int zoneX = x;
            p.setClipRect(zoneX, 0, MSG_W, height());

            // 图标
            drawZoneIcon(p, zoneX + 4, height() / 2, ICO_MSG, clrText);

            int zx = zoneX + 4 + ICON_W;
            if (!m_notifications.isEmpty())
            {
                const NotificationItem& msg = m_notifications[m_nCurMsg % m_notifications.size()];
                QString lvlText = (msg.severity == 2) ? QStringLiteral("错误")
                                 : (msg.severity == 1) ? QStringLiteral("警告")
                                 : QStringLiteral("提示");
                QColor lvlClr = (msg.severity == 2) ? TK_CLR(CLR_StatusDanger)
                               : (msg.severity == 1) ? TK_CLR(CLR_PrimaryNormal)
                               : clrText;

                // 级别标签（着色）
                p.setFont(fontLabel);
                p.setPen(lvlClr);
                p.drawText(zx, nCenterY, lvlText);
                zx += fmL.horizontalAdvance(lvlText) + 8;

                // 消息正文（超出宽度省略）
                int badgeSpace = (m_nUnread > 0 ? 24 : 0) + 8;
                int textMaxW = (zoneX + MSG_W - badgeSpace) - zx;
                if (textMaxW > 20)
                {
                    QString msgText = fmL.elidedText(msg.text, Qt::ElideRight, textMaxW);
                    p.setPen(clrText);
                    p.drawText(zx, nCenterY, msgText);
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
                QString cntStr = m_nUnread > 99 ? QStringLiteral("99+")
                                                : QString::number(m_nUnread);
                p.setFont(fontVal);
                QFontMetrics fmB(fontVal);
                int cntW = fmB.horizontalAdvance(cntStr);
                int bdW = qMax(14, cntW + 8);
                int bdH = 14;
                int bdX = zoneX + MSG_W - bdW - 8;
                int bdY = (height() - bdH) / 2;

                p.setBrush(TK_CLR(CLR_StatusDanger));
                p.setPen(Qt::NoPen);
                p.drawRoundedRect(QRectF(bdX, bdY, bdW, bdH), bdH / 2.0, bdH / 2.0);
                p.setPen(QColor(255, 255, 255));
                p.drawText(QRect(bdX, bdY, bdW, bdH), Qt::AlignCenter, cntStr);
            }
            p.setClipping(false);

            // 整个消息区可点击
            m_bellRect = QRect(zoneX, 0, MSG_W, height());
            x = zoneX + MSG_W;
        }
        drawVLine(x);
        x += 8;

        // ===== Zone D: 指数竖向轮播（固定 LEFT_W px） =====
        int nLeftX = x;
        int nLeftW = LEFT_W;
        m_indexZoneRect = QRect(nLeftX, 0, nLeftW, height());

        p.setClipRect(nLeftX, 0, nLeftW, height());

        // 先画图标，再裁剪内容区排除图标区域
        drawZoneIcon(p, nLeftX + 4, height() / 2, ICO_INDEX, clrText);
        int nIndexContentX = nLeftX + 4 + ICON_W;
        p.setClipRect(nIndexContentX, 0, nLeftW - 4 - ICON_W, height());

        int nCurIdx = m_nCurIndex;
        if (m_indices.isEmpty())
        {
            p.setClipping(false);
            drawVLine(nLeftX + nLeftW);
            // 跳到 Zone E
        }
        else
        {
        int nNextIdx = (m_nCurIndex + 1) % m_indices.size();
        const IndexItem& curItem = m_indices[nCurIdx];
        const IndexItem& nextItem = m_indices[nNextIdx];

        int nSlideH = height();
        int curOffsetY = static_cast<int>(-m_indexOffset * nSlideH);
        int nextOffsetY = static_cast<int>((1.0 - m_indexOffset) * nSlideH);

        auto drawIndexItem = [&](const IndexItem& item, int yOffset)
        {
            int y = nCenterY + yOffset;
            if (y < -fmL.ascent() || y > height() + fmL.descent())
                return;

            int ix = nIndexContentX;
            // 指数名
            p.setFont(fontLabel);
            p.setPen(clrText);
            p.drawText(ix, y, item.name);
            ix += fmL.horizontalAdvance(item.name) + 16;

            // 数值（带涨跌色）
            p.setFont(fontVal);
            QFontMetrics fmVB(fontVal);
            QColor clrVal = TK_CLR(item.colorId);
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
        int nMidX = nLeftX + nLeftW + 1;
        int nMidW = nClockSepX - nMidX - 1;
        m_watchZoneRect = QRect(nMidX, 0, nMidW, height());
        if (nMidW > 0)
        {
            p.setClipRect(nMidX, 0, nMidW, height());

            int nPad = 12;
            int nSep = 28;

            // 单轮总宽度（名称用 fmL，价格/涨跌/涨跌幅用 fmV）
            int nTotalW = 0;
            for (int i = 0; i < m_watchlist.size(); ++i)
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
                    int wx = nMidX + (nMidW - nTotalW) / 2;
                    int wy = nCenterY;
                    for (int i = 0; i < m_watchlist.size(); ++i)
                    {
                        const WatchItem& w = m_watchlist[i];
                        p.setFont(fontLabel);
                        p.setPen(clrText);
                        p.drawText(wx, wy, w.name);
                        wx += w.nameW + 12;
                        p.setFont(fontVal);
                        QColor clrVal = TK_CLR(w.colorId);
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
                    int nMod = m_nScrollOffset % nTotalW;
                    if (nMod >= 0) nMod -= nTotalW;
                    m_nScrollOffset = nMod;

                    for (int nRound = 0; nRound < 2; ++nRound)
                    {
                        int wx = nMidX + nPad + m_nScrollOffset + nRound * nTotalW;
                        int wy = nCenterY;

                        for (int i = 0; i < m_watchlist.size(); ++i)
                        {
                            const WatchItem& w = m_watchlist[i];
                            p.setFont(fontLabel);
                            p.setPen(clrText);
                            p.drawText(wx, wy, w.name);
                            wx += w.nameW + 12;
                            p.setFont(fontVal);
                            QColor clrVal = TK_CLR(w.colorId);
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
            QMenu menu(this);

            // 标题项
            QAction* pTitle = menu.addAction(QStringLiteral("消息"));
            QFont titleFont = pTitle->font();
            titleFont.setBold(true);
            pTitle->setFont(titleFont);
            pTitle->setEnabled(false);
            menu.addSeparator();

            // 最近 10 条（倒序）
            int nStart = m_notifications.size() - 1;
            int nEnd = qMax(0, m_notifications.size() - 10);
            for (int i = nStart; i >= nEnd; --i)
            {
                const NotificationItem& n = m_notifications[i];
                QColor clr;
                if (n.severity == 2)      clr = TK_CLR(CLR_StatusDanger);
                else if (n.severity == 1) clr = TK_CLR(CLR_PrimaryNormal);
                else                      clr = TK_CLR(CLR_TXT_Normal);

                QPixmap pix(10, 10);
                pix.fill(Qt::transparent);
                {
                    QPainter pp(&pix);
                    pp.setRenderHint(QPainter::Antialiasing);
                    pp.setBrush(clr);
                    pp.setPen(Qt::NoPen);
                    pp.drawRoundedRect(0, 0, 10, 10, 2, 2);
                }
                QString qsText = QStringLiteral("[%1] %2")
                    .arg(n.time.toString("HH:mm"), n.text);
                QAction* pAct = menu.addAction(QIcon(pix), qsText);
                pAct->setEnabled(false);  // 仅展示，不触发动作
            }

            if (m_notifications.isEmpty())
            {
                QAction* pEmpty = menu.addAction(QStringLiteral("暂无消息"));
                pEmpty->setEnabled(false);
            }

            menu.addSeparator();
            QAction* pReadAll = menu.addAction(QStringLiteral("全部已读"));
            QAction* pClear   = menu.addAction(QStringLiteral("清空"));
            QObject::connect(pReadAll, &QAction::triggered, this, [this]() { markAllRead(); });
            QObject::connect(pClear, &QAction::triggered, this, [this]() { clearMessages(); });
            // 菜单关闭即视为已查看
            QObject::connect(&menu, &QMenu::aboutToHide, this, [this]() { markAllRead(); });

            // 紧贴消息区域上方弹出
            QSize menuSize = menu.sizeHint();
            QPoint popupPos = mapToGlobal(m_bellRect.topLeft() - QPoint(0, menuSize.height() + 4));
            menu.exec(popupPos);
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
            const auto& sources = pMgr->quoteSources();
            int nNormal = pMgr->activeNormalIndex();
            int nCentral = pMgr->activeCentralizedIndex();

            QString qsMsg;
            if (nNormal >= 0 && nNormal < (int)sources.size()
                && sources[nNormal].nSubMode == tksc::XTQM_NORMAL)
            {
                const auto& cfg = sources[nNormal].config;
                qsMsg += QStringLiteral("普通：%1:%2").arg(
                    QString::fromStdString(cfg.strHost)).arg(cfg.nPort);
            }
            if (nCentral >= 0 && nCentral < (int)sources.size()
                && sources[nCentral].nSubMode == tksc::XTQM_CENTRALIZED)
            {
                const auto& cfg = sources[nCentral].config;
                if (!qsMsg.isEmpty()) qsMsg += "  |  ";
                qsMsg += QStringLiteral("集中：%1:%2").arg(
                    QString::fromStdString(cfg.strHost)).arg(cfg.nPort);
            }
            if (qsMsg.isEmpty())
                qsMsg = QStringLiteral("行情源未连接");
            addMessage(QStringLiteral("行情源：%1").arg(qsMsg), 0);
        }
    }

    void CStatusBarManager::editTradeAddress()
    {
        QMessageBox::information(this, QStringLiteral("交易服务"),
            QStringLiteral("交易服务尚未实现（Mock），暂不支持修改地址。"));
    }
}
