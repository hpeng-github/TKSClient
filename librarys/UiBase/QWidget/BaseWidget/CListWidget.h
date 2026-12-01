/*
 *  CListWidget — QListWidget 的 UiBase 封装
 *  继承 CEventWidgetT<QListWidget>，参与 deliverEvent 事件传递
 *  业务面板不直接用 QListWidget
 *
 *  @since: 2026-11-13
 */

#ifndef __TKB_LIBRARY_BASEWIDGET_CLISTWIDGET_H__
#define __TKB_LIBRARY_BASEWIDGET_CLISTWIDGET_H__

#include <UiEvent/CEventWidgetT.h>
#include <UiResource/IUiResourceHandler.h>
#include <QtWidgets/qlistwidget.h>

namespace tkb
{
    TK_CLS_PTR_DECL(CListWidgetPrivate)

    class DLL_TRANS_BASEWIDGET CListWidget : public CEventWidgetT<QListWidget>, public IUiResourceHandler
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(CListWidgetPrivate, CEventWidgetT<QListWidget>)
    public:
        explicit CListWidget(QWidget* parent = nullptr);
        virtual ~CListWidget();
    };
}

#endif // __TKB_LIBRARY_BASEWIDGET_CLISTWIDGET_H__
