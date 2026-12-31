#ifndef __TKC_UI_TRADE_CTRADEPAGEBASE_H__
#define __TKC_UI_TRADE_CTRADEPAGEBASE_H__

#include <QWidget/BaseWidget/CWidget.h>
namespace tkb { class CTableWidget; }

namespace tkb
{
    class CWidgetList;
}

namespace tkc
{
    struct TradeCard
    {
        QString title;
        QString value;
        QColor  color;
    };

    class CTradePageBase : public tkb::CWidget
    {
    public:
        CTradePageBase(const QString& name, const QString& title, QWidget* parent = nullptr);
        virtual ~CTradePageBase();

    protected:
        tkb::CWidgetList* m_pLayout;

        void addRow(const QString& label, QWidget* pControl);
        void addDataRow(const QStringList& columns);
        void addHeaderRow(const QStringList& columns);
        void addCard(const QString& title, const QString& value, const QColor& color);
        // 横向卡片行: 多个卡片并排
        void addCardRow(const QList<TradeCard>& cards);
        // 添加 QTableWidget (自动应用主题样式)
        tkb::CTableWidget* addTable(const QStringList& headers, const QList<QStringList>& rows);
        void addSpacing(r_int32 nSpace);
    };
}

#endif
