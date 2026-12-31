/*
 *  CTabWidget — QTabWidget 的 UiBase 封装
 *  继承 CEventWidgetT<QTabWidget>，参与 deliverEvent 事件传递
 *  业务面板不直接用 QTabWidget
 *
 *  @since: 2026-12-21
 */

#ifndef __TKB_LIBRARY_BASEWIDGET_CTABWIDGET_H__
#define __TKB_LIBRARY_BASEWIDGET_CTABWIDGET_H__

#include <UiEvent/CEventWidgetT.h>
#include <UiResource/IUiResourceHandler.h>
#include <QtWidgets/qtabwidget.h>

namespace tkb
{
    TK_CLS_PTR_DECL(CTabWidgetPrivate)

    class DLL_TRANS_BASEWIDGET CTabWidget : public CEventWidgetT<QTabWidget>, public IUiResourceHandler
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(CTabWidgetPrivate, CEventWidgetT<QTabWidget>)
    public:
        explicit CTabWidget(QWidget* parent = nullptr);
        virtual ~CTabWidget();
    };
}

#endif // __TKB_LIBRARY_BASEWIDGET_CTABWIDGET_H__
