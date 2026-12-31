#include "CTableWidget.h"
#include <UiResource/CThemeManager.h>

namespace tkb
{
    class CTableWidgetPrivate
    {
    public:
        CTableWidgetPrivate(CTableWidget* _this)
            : impl(_this)
        {}
        CTableWidget* impl;
    };

    CTableWidget::CTableWidget(QWidget* parent /*= nullptr*/)
        : CEventWidgetT<QTableWidget>(parent)
    {
        QPalette pal = palette();
        pal.setColor(QPalette::Base, TK_CLR(CLR_WIDGET_Quote));
        pal.setColor(QPalette::Text, TK_CLR(CLR_TXT_Normal));
        pal.setColor(QPalette::HighlightedText, TK_CLR(CLR_TXT_InvertNormal));
        pal.setColor(QPalette::Highlight, TK_CLR(CLR_TABLE_SelectedBg));
        setPalette(pal);
        setAutoFillBackground(true);
    }

    CTableWidget::CTableWidget(r_int32 nRows, r_int32 nColumns, QWidget* parent)
        : CEventWidgetT<QTableWidget>(parent)
    {
        setRowCount(nRows);
        setColumnCount(nColumns);
    }

    CTableWidget::~CTableWidget()
    {
    }
}
