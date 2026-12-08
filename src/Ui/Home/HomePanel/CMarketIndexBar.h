#ifndef __TKC_UI_HOME_CMARKETINDEXBAR_H__
#define __TKC_UI_HOME_CMARKETINDEXBAR_H__
#include <QWidget/BaseWidget/CWidget.h>
#include <Quote/tks_QuoteStructs_Def.h>

#include <QList>
#include <QString>
#include <QIcon>
#include <QFont>

namespace tkc
{
    struct IndexEntry
    {
        const char* exchange;
        const char* code;
        const char* name;
        r_uint64 key;
        double basePrice;  // 假数据模式的基础价格 (0=从价格中心读取)
    };

    /// 指数卡片行 — 自绘, 每张卡片: 左上名称/第二行指数/第三行涨跌+涨跌幅
    class CMarketIndexBar : public tkb::CWidget
    {
    public:
        CMarketIndexBar(QWidget* parent = nullptr);
        void setIndices(const QList<IndexEntry>& entries);
        void setFakeMode(bool bFake);  // 假数据模式 (期权)
        void setFutureMode(bool bFuture);  // 期货模式: 用 getFuturePrice 取数据
        void refreshData();
    protected:
        void paintEvent(QPaintEvent* e) override;
    private:
        void cacheIcons();
        void cacheFonts();
        QList<IndexEntry> m_entries;
        bool m_bFakeMode = false;
        bool m_bFutureMode = false;

        struct IndexData
        {
            double dLastPrice = 0;
            double dUpDown = 0;
            double dUpDownRate = 0;
        };
        QList<IndexData> m_data;

        QIcon m_iconUp;
        QIcon m_iconDown;
        QIcon m_iconFlat;
        QFont m_fontBase;
        QFont m_fontName;
        QFont m_fontValue;
        QFont m_fontChange;
    };
}

#endif // __TKC_UI_HOME_CMARKETINDEXBAR_H__
