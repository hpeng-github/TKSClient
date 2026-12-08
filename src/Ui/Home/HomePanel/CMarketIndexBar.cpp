#include "CMarketIndexBar.h"

#include <DataCenter/CQuotePriceCenter.h>
#include <UiResource/CThemeDef.h>
#include <UiResource/CThemeManager.h>
#include <UiResource/CQtAwesomeHelper.h>
#include <QtAwesome/QtAwesome.h>
#include <utils/Func/CMathex.h>

#include <QPainter>
#include <QTime>
#include <QRandomGenerator>
#include <string>

namespace tkc
{
    CMarketIndexBar::CMarketIndexBar(QWidget* parent)
        : tkb::CWidget("market_index_bar", parent)
        , m_bFakeMode(false)
    {
        setFixedHeight(90);
        cacheFonts();
        cacheIcons();
    }

    void CMarketIndexBar::cacheIcons()
    {
        QColor clrUp   = TK_CLR(tkb::CLR_Price_Up_Bright);
        QColor clrDown = TK_CLR(tkb::CLR_Price_Down_Bright);
        QColor clrFlat = TK_CLR(tkb::CLR_Price_Flat_Bright);

        QVariantMap iconOptsUp;
        iconOptsUp["color"] = QVariant::fromValue(clrUp);
        m_iconUp   = tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_arrow_trend_up, iconOptsUp);

        QVariantMap iconOptsDown;
        iconOptsDown["color"] = QVariant::fromValue(clrDown);
        m_iconDown = tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_arrow_trend_up, iconOptsDown);

        QVariantMap iconOptsFlat;
        iconOptsFlat["color"] = QVariant::fromValue(clrFlat);
        m_iconFlat = tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_arrow_trend_up, iconOptsFlat);
    }

    void CMarketIndexBar::cacheFonts()
    {
        m_fontBase   = TK_FNT(tkb::FNT_StatusBar);
        m_fontName   = m_fontBase; m_fontName.setBold(true); m_fontName.setPointSize(9);
        m_fontValue  = m_fontBase; m_fontValue.setBold(true); m_fontValue.setPointSize(16);
        m_fontChange = m_fontBase; m_fontChange.setPointSize(9);
    }

    void CMarketIndexBar::setIndices(const QList<IndexEntry>& entries)
    {
        m_entries = entries;
        m_data.clear();
        m_data.resize(entries.size());
        refreshData();
    }

    void CMarketIndexBar::setFakeMode(bool bFake)
    {
        m_bFakeMode = bFake;
    }

    void CMarketIndexBar::setFutureMode(bool bFuture)
    {
        m_bFutureMode = bFuture;
    }

    void CMarketIndexBar::refreshData()
    {
        if (m_bFakeMode)
        {
            // 假数据模式: 基于基础价格生成随机波动
            QRandomGenerator rng(QTime::currentTime().msec());
            for (r_int32 i = 0; i < m_entries.size(); ++i)
            {
                double dBase = m_entries[i].basePrice;
                if (dBase <= 0)
                {
                    m_data[i] = IndexData();
                    continue;
                }
                double dRate = (rng.bounded(200) - 100) / 100.0;  // -1.00 ~ +1.00
                m_data[i].dLastPrice  = dBase * (1.0 + dRate / 100.0);
                m_data[i].dUpDown     = m_data[i].dLastPrice - dBase;
                m_data[i].dUpDownRate = dRate;
            }
            update();
            return;
        }

        // 期货模式: 用 getFuturePrice 取真实期货价格
        if (m_bFutureMode)
        {
            for (r_int32 i = 0; i < m_entries.size(); ++i)
            {
                tks::CFutureInstrumentPricePtr pPrice = tkd::CQuotePriceCenter::instance()->getFuturePrice(
                    std::string(m_entries[i].exchange),
                    std::string(m_entries[i].code));
                if (pPrice && pPrice->m_dLastPrice > 0)
                {
                    m_data[i].dLastPrice  = pPrice->m_dLastPrice;
                    m_data[i].dUpDown     = pPrice->m_dUpDown;
                    m_data[i].dUpDownRate = pPrice->m_dUpDownRate;
                }
                else
                {
                    m_data[i] = IndexData();
                }
            }
            update();
            return;
        }

        // 股票模式: 用 getPrice 取真实股票价格
        for (r_int32 i = 0; i < m_entries.size(); ++i)
        {
            tks::CStockInstrumentPricePtr pPrice = tkd::CQuotePriceCenter::instance()->getPrice(
                std::string(m_entries[i].exchange),
                std::string(m_entries[i].code));
            if (pPrice && pPrice->m_dLastPrice > 0)
            {
                m_data[i].dLastPrice  = pPrice->m_dLastPrice;
                m_data[i].dUpDown     = pPrice->m_dUpDown;
                m_data[i].dUpDownRate = pPrice->m_dUpDownRate;
            }
            else
            {
                m_data[i] = IndexData();
            }
        }
        update();
    }

    void CMarketIndexBar::paintEvent(QPaintEvent* e)
    {
        Q_UNUSED(e);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setRenderHint(QPainter::TextAntialiasing);

        r_int32 nW = width();
        r_int32 nH = height();
        r_int32 nCount = m_entries.size();
        if (nCount == 0) return;

        // ── 颜色 ──
        QColor clrBase = TK_CLR(tkb::CLR_BasicBase);
        QColor clrDeep = TK_CLR(tkb::CLR_BasicBaseDeep);
        QColor clrBorder = TK_CLR(tkb::CLR_BasicBorder);
        QColor clrUp   = TK_CLR(tkb::CLR_Price_Up_Bright);
        QColor clrDown = TK_CLR(tkb::CLR_Price_Down_Bright);
        QColor clrFlat = TK_CLR(tkb::CLR_Price_Flat_Bright);
        QColor clrText = TK_CLR(tkb::CLR_TXT_Normal);
        QColor clrDim  = TK_CLR(tkb::CLR_TXT_DetailsNormal);

        // ── 卡片布局 ──
        r_int32 nGap = 8;
        r_int32 nCardW = (nW - nGap * (nCount - 1)) / nCount;
        r_int32 nRadius = 8;

        for (r_int32 i = 0; i < nCount; ++i)
        {
            r_int32 cardX = i * (nCardW + nGap);
            QRect cardRect(cardX, 0, nCardW, nH);

            // 卡片背景
            p.setPen(Qt::NoPen);
            p.setBrush(clrBase);
            p.drawRoundedRect(cardRect, nRadius, nRadius);

            // 边框
            p.setPen(QPen(clrBorder, 1));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(cardRect, nRadius, nRadius);

            const IndexData& data = m_data[i];

            // 涨跌色
            QColor clrPrice = tku::isGreater(data.dUpDownRate, 0.0) ? clrUp
                          : (tku::isLess(data.dUpDownRate, 0.0) ? clrDown : clrFlat);

            r_int32 nPad = 12;

            // 右上角图标 (Font Awesome 趋势上升)
            const QIcon& icon = tku::isGreater(data.dUpDownRate, 0.0) ? m_iconUp
                              : (tku::isLess(data.dUpDownRate, 0.0) ? m_iconDown : m_iconFlat);
            icon.paint(&p, cardX + nCardW - 28, 8, 16, 16);

            // ── 第一行: 名称 (左上角) ──
            p.setFont(m_fontName);
            p.setPen(clrDim);
            p.drawText(cardX + nPad, 8, nCardW - nPad * 2, 18,
                       Qt::AlignVCenter | Qt::AlignLeft,
                       QString::fromUtf8(m_entries[i].name));

            // ── 第二行: 指数值 ──
            if (data.dLastPrice > 0)
            {
                p.setFont(m_fontValue);
                p.setPen(clrPrice);
                p.drawText(cardX + nPad, 26, nCardW - nPad * 2, 28,
                           Qt::AlignVCenter | Qt::AlignLeft,
                           QString::number(data.dLastPrice, 'f', 2));
            }
            else
            {
                p.setFont(m_fontValue);
                p.setPen(clrDim);
                p.drawText(cardX + nPad, 26, nCardW - nPad * 2, 28,
                           Qt::AlignVCenter | Qt::AlignLeft, QStringLiteral("--"));
            }

            // ── 第三行: 涨跌 + 涨跌幅 ──
            if (data.dLastPrice > 0)
            {
                QString sUpDown = (data.dUpDown >= 0 ? "+" : "") + QString::number(data.dUpDown, 'f', 2);
                QString sRate   = (data.dUpDownRate >= 0 ? "+" : "") + QString::number(data.dUpDownRate, 'f', 2) + "%";
                QString sChg = sUpDown + "  " + sRate;

                p.setFont(m_fontChange);
                p.setPen(clrPrice);
                p.drawText(cardX + nPad, 58, nCardW - nPad * 2, 22,
                           Qt::AlignVCenter | Qt::AlignLeft, sChg);
            }
        }
    }
}
