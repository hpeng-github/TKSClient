#ifndef __TKC_UI_HOME_CMARKETSEGMENTTABLE_H__
#define __TKC_UI_HOME_CMARKETSEGMENTTABLE_H__
#include <QWidget/BaseWidget/CWidget.h>
#include <DataCenter/CMarketStatsCollector.h>
#include <quoter/QuoteMeta.h>

#include <QStringList>
#include <QIcon>
#include <QFont>
#include <QVector>
#include <vector>

namespace tkc
{
    /// 涨跌统计表 — 板块为行, 统计指标为列
    class CMarketSegmentTable : public tkb::CWidget
    {
    public:
        CMarketSegmentTable(QWidget* parent = nullptr);
        void setSegmentStats(const std::vector<tkd::MarketStats>& stats);
        void setCustomNames(const QStringList& names);  // 覆盖默认板块名
        void setSegmentDefs(const std::vector<tkd::SegmentDef>& segs);  // 外部板块定义
        void setDomain(tkq::ESecurityDomain eDomain);  // 当前域 (决定弹窗数据源)
    protected:
        void paintEvent(QPaintEvent* e) override;
        void mousePressEvent(QMouseEvent* e) override;
        void mouseMoveEvent(QMouseEvent* e) override;
    private:
        void cacheIcons();
        void cacheFonts();
        void recacheIcons();

        std::vector<tkd::MarketStats> m_segStats;
        QStringList m_customNames;
        QVector<QIcon> m_cachedIcons;
        QFont m_fontBase;
        QFont m_fontHeader;
        QFont m_fontName;
        QFont m_fontValue;

        // 外部板块定义 (为空时回退到 CMarketStatsCollector::segments())
        std::vector<tkd::SegmentDef> m_segmentDefs;
        // 自定义图标
        QVector<r_int32> m_iconChars;
        QVector<QColor> m_iconColors;
        // 当前域
        tkq::ESecurityDomain m_eDomain = tkq::TKSD_EQUITY;
    };
}

#endif // __TKC_UI_HOME_CMARKETSEGMENTTABLE_H__
