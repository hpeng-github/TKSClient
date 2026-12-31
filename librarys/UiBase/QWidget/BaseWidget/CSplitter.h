/*
 *  CSplitter — QSplitter 的 UiBase 封装
 *  继承 CEventWidgetT<QSplitter>，参与 deliverEvent 事件传递
 *
 *  @since: 2026-12-21
 */

#ifndef __TKB_LIBRARY_BASEWIDGET_CSPLITTER_H__
#define __TKB_LIBRARY_BASEWIDGET_CSPLITTER_H__

#include <UiEvent/CEventWidgetT.h>
#include <UiResource/IUiResourceHandler.h>
#include <QtWidgets/qsplitter.h>

namespace tkb
{
    TK_CLS_PTR_DECL(CSplitterPrivate)

    class DLL_TRANS_BASEWIDGET CSplitter : public CEventWidgetT<QSplitter>, public IUiResourceHandler
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(CSplitterPrivate, CEventWidgetT<QSplitter>)
    public:
        explicit CSplitter(QWidget* parent = nullptr);
        explicit CSplitter(Qt::Orientation eOrientation, QWidget* parent = nullptr);
        virtual ~CSplitter();
    };
}

#endif // __TKB_LIBRARY_BASEWIDGET_CSPLITTER_H__
