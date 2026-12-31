/*
 *  CTableWidget — QTableWidget 的 UiBase 封装
 *  继承 CEventWidgetT<QTableWidget>，参与 deliverEvent 事件传递
 *
 *  @since: 2026-12-21
 */

#ifndef __TKB_LIBRARY_BASEWIDGET_CTABLEWIDGET_H__
#define __TKB_LIBRARY_BASEWIDGET_CTABLEWIDGET_H__

#include <UiEvent/CEventWidgetT.h>
#include <UiResource/IUiResourceHandler.h>
#include <QtWidgets/qtablewidget.h>

namespace tkb
{
    TK_CLS_PTR_DECL(CTableWidgetPrivate)

    class DLL_TRANS_BASEWIDGET CTableWidget : public CEventWidgetT<QTableWidget>, public IUiResourceHandler
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(CTableWidgetPrivate, CEventWidgetT<QTableWidget>)
    public:
        explicit CTableWidget(QWidget* parent = nullptr);
        explicit CTableWidget(r_int32 nRows, r_int32 nColumns, QWidget* parent = nullptr);
        virtual ~CTableWidget();
    };
}

#endif // __TKB_LIBRARY_BASEWIDGET_CTABLEWIDGET_H__
