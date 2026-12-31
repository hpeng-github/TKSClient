#ifndef __TKB_LIBRARY_BASEWIDGET_CPLAINTEXTEDIT_H__
#define __TKB_LIBRARY_BASEWIDGET_CPLAINTEXTEDIT_H__

#include <QtWidgets/qplaintextedit.h>
#include <UiEvent/CEventWidgetT.h>
#include <UiResource/IUiResourceHandler.h>

namespace tkb
{
    class DLL_TRANS_BASEWIDGET CPlainTextEdit : public CEventWidgetT<QPlainTextEdit>, public IUiResourceHandler
    {
        Q_OBJECT
    public:
        CPlainTextEdit(QWidget* parent = nullptr);
        virtual ~CPlainTextEdit();
    };
}

#endif // __TKB_LIBRARY_BASEWIDGET_CPLAINTEXTEDIT_H__
