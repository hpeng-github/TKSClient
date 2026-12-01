#ifndef __TKC_UI_HOME_CMARKETSEGMENTTABLE_H__
#define __TKC_UI_HOME_CMARKETSEGMENTTABLE_H__
#include <QWidget/BaseWidget/CWidget.h>
#include <DataCenter/CMarketStatsCollector.h>

#include <QStringList>
#include <QIcon>
#include <QFont>
#include <QVector>

namespace tkc
{
    /// 涨跌统计表 — 板块为行, 统计指标为列
    class CMarketSegmentTable : public tkb::CWidget
    {
    public:
        CMarketSegmentTable(QWidget* parent = nullptr);
        void setSegmentStats(const std::vector<tkd::MarketStats>& stats);
        void setCustomNames(const QStringList& names);  // 覆盖默认板块名
    protected:
        void paintEvent(QPaintEvent* e) override;
        void mousePressEvent(QMouseEvent* e) override;
        void mouseMoveEvent(QMouseEvent* e) override;
    private:
        void cacheIcons();
        void cacheFonts();
        std::vector<tkd::MarketStats> m_segStats;
        QStringList m_customNames;
        QVector<QIcon> m_cachedIcons;
        QFont m_fontBase;
        QFont m_fontHeader;
        QFont m_fontName;
        QFont m_fontValue;
    };
}

#endif // __TKC_UI_HOME_CMARKETSEGMENTTABLE_H__
