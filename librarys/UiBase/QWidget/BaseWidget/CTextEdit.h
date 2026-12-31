#ifndef __TKB_LIBRARY_BASEWIDGET_CTEXTEDIT_H__
#define __TKB_LIBRARY_BASEWIDGET_CTEXTEDIT_H__

#include <QtWidgets/qtextedit.h>
#include <UiEvent/CEventWidgetT.h>
#include <utils_ui/commonStruct.h>
#include <UiResource/IUiResourceHandler.h>

namespace tkb
{
    class DLL_TRANS_BASEWIDGET CTextEdit : public CEventWidgetT<QTextEdit>, public IUiResourceHandler
    {
        Q_OBJECT
    public:
        CTextEdit(QWidget* parent = nullptr);
        virtual ~CTextEdit();

    protected:
        virtual void paintEvent(QPaintEvent* e) override;
    };
}

#endif // __TKB_LIBRARY_BASEWIDGET_CTEXTEDIT_H__
