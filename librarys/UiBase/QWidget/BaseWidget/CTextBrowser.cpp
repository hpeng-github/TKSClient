#include "CTextBrowser.h"
#include <UiResource/CThemeManager.h>

namespace tkb
{
    class CTextBrowserPrivate
    {
    public:
        CTextBrowserPrivate(CTextBrowser* _this)
            : impl(_this)
        {}
        CTextBrowser* impl;
    };

    CTextBrowser::CTextBrowser(QWidget* parent /*= nullptr*/)
        : CEventWidgetT<QTextBrowser>(parent)
    {
        QPalette pal = palette();
        pal.setColor(QPalette::Base, TK_CLR(CLR_WIDGET_Quote));
        pal.setColor(QPalette::Text, TK_CLR(CLR_TXT_Normal));
        setPalette(pal);
        setOpenExternalLinks(false);
    }

    CTextBrowser::~CTextBrowser()
    {
    }
}
