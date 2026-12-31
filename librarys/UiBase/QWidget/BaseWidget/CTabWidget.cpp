#include "CTabWidget.h"
#include <UiResource/CThemeManager.h>

namespace tkb
{
    class CTabWidgetPrivate
    {
    public:
        CTabWidgetPrivate(CTabWidget* _this)
            : impl(_this)
        {}
        CTabWidget* impl;
    };

    CTabWidget::CTabWidget(QWidget* parent /*= nullptr*/)
        : CEventWidgetT<QTabWidget>(parent)
    {
        QPalette pal = palette();
        pal.setColor(QPalette::Base, TK_CLR(CLR_WIDGET_Quote));
        pal.setColor(QPalette::Text, TK_CLR(CLR_TXT_Normal));
        pal.setColor(QPalette::HighlightedText, TK_CLR(CLR_TXT_InvertNormal));
        pal.setColor(QPalette::Highlight, TK_CLR(CLR_TABLE_SelectedBg));
        setPalette(pal);
        setAutoFillBackground(true);
    }

    CTabWidget::~CTabWidget()
    {
    }
}
