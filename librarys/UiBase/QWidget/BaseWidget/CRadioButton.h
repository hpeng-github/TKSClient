/*
 *  CRadioButton — QRadioButton 的 UiBase 封装
 *  继承 CEventWidgetT<QRadioButton>，参与 deliverEvent 事件传递
 *
 *  @since: 2026-12-21
 */

#ifndef __TKB_LIBRARY_BASEWIDGET_CRADIOBUTTON_H__
#define __TKB_LIBRARY_BASEWIDGET_CRADIOBUTTON_H__

#include <UiEvent/CEventWidgetT.h>
#include <UiResource/IUiResourceHandler.h>
#include <QtWidgets/qradiobutton.h>

namespace tkb
{
    TK_CLS_PTR_DECL(CRadioButtonPrivate)

    class DLL_TRANS_BASEWIDGET CRadioButton : public CEventWidgetT<QRadioButton>, public IUiResourceHandler
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(CRadioButtonPrivate, CEventWidgetT<QRadioButton>)
    public:
        explicit CRadioButton(QWidget* parent = nullptr);
        explicit CRadioButton(const QString& qsText, QWidget* parent = nullptr);
        virtual ~CRadioButton();
    };
}

#endif // __TKB_LIBRARY_BASEWIDGET_CRADIOBUTTON_H__
