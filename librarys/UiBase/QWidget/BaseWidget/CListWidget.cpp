#include "CListWidget.h"
#include <UiResource/CThemeManager.h>

namespace tkb
{
    class CListWidgetPrivate
    {
    public:
        CListWidgetPrivate(CListWidget* _this)
            : impl(_this)
        {}
        CListWidget* impl;
    };

    CListWidget::CListWidget(QWidget* parent /*= nullptr*/)
        : CEventWidgetT<QListWidget>(parent)
    {
        QPalette pal = palette();
        pal.setColor(QPalette::Base, TK_CLR(CLR_WIDGET_Quote));
        pal.setColor(QPalette::Text, TK_CLR(CLR_TXT_Normal));
        pal.setColor(QPalette::HighlightedText, TK_CLR(CLR_TXT_InvertNormal));
        pal.setColor(QPalette::Highlight, TK_CLR(CLR_TABLE_SelectedBg));
        setPalette(pal);
        setAutoFillBackground(true);
    }

    CListWidget::~CListWidget()
    {
    }
}
