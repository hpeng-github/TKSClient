#ifndef __TKC_UI_HOME_CMARKETDISTTABLE_H__
#define __TKC_UI_HOME_CMARKETDISTTABLE_H__
#include <QWidget/BaseWidget/CWidget.h>
#include <DataCenter/CMarketStatsCollector.h>

#include <QStringList>
#include <QIcon>
#include <QFont>
#include <QVector>

namespace tkc
{
    /// 涨幅分布 — 每板块一张卡片, 卡片内12条迷你水平条, 按行对齐(隐形表格)
    class CMarketDistTable : public tkb::CWidget
    {
    public:
        CMarketDistTable(QWidget* parent = nullptr);
        void setSegmentStats(const std::vector<tkd::MarketStats>& stats);
        void setCustomNames(const QStringList& names);
    protected:
        void paintEvent(QPaintEvent* e) override;
        void mousePressEvent(QMouseEvent* e) override;
        void mouseMoveEvent(QMouseEvent* e) override;
    private:
        void cacheIcons();
        void cacheFonts();
        struct LabelDef
        {
            const char* left;    // ~ 左侧文本 (空=居中标签)
            const char* right;   // ~ 右侧文本 或 居中标签 (LU/FT/LD)
            bool        center;  // true=居中绘制 right
        };
        static const LabelDef s_labelDefs[11];
        std::vector<tkd::MarketStats> m_segStats;
        QStringList m_customNames;
        QVector<QIcon> m_cachedIcons;
        QFont m_fontBase;
        QFont m_fontTitle;
        QFont m_fontLabel;
        QFont m_fontNum;
    };
}

#endif // __TKC_UI_HOME_CMARKETDISTTABLE_H__
