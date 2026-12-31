/*
 *  CTextBrowser — QTextBrowser 的 UiBase 封装
 *  继承 CEventWidgetT<QTextBrowser>，参与 deliverEvent 事件传递
 *  业务面板不直接用 QTextBrowser
 *
 *  @since: 2026-12-21
 */

#ifndef __TKB_LIBRARY_BASEWIDGET_CTEXTBROWSER_H__
#define __TKB_LIBRARY_BASEWIDGET_CTEXTBROWSER_H__

#include <UiEvent/CEventWidgetT.h>
#include <UiResource/IUiResourceHandler.h>
#include <QtWidgets/qtextbrowser.h>

namespace tkb
{
    TK_CLS_PTR_DECL(CTextBrowserPrivate)

    class DLL_TRANS_BASEWIDGET CTextBrowser : public CEventWidgetT<QTextBrowser>, public IUiResourceHandler
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(CTextBrowserPrivate, CEventWidgetT<QTextBrowser>)
    public:
        explicit CTextBrowser(QWidget* parent = nullptr);
        virtual ~CTextBrowser();
    };
}

#endif // __TKB_LIBRARY_BASEWIDGET_CTEXTBROWSER_H__
