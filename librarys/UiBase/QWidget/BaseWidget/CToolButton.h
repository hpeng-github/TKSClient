#ifndef __TKB_LIBRARY_BASEWIDGET_CTOOLBUTTON_H__
#define __TKB_LIBRARY_BASEWIDGET_CTOOLBUTTON_H__

#include <UiEvent/CEventWidgetT.h>
#include <utils_ui/commonStruct.h>
#include <UiResource/IUiResourceHandler.h>

namespace tkb
{
    class DLL_TRANS_BASEWIDGET CToolButton : public CEventWidgetT<QToolButton>, public IUiResourceHandler
    {
        Q_OBJECT
    public:
        CToolButton(int nID, QWidget* parent = nullptr);
        CToolButton(int nID, const QString& qsSvgFile, QWidget* parent = nullptr);
        virtual ~CToolButton();

    protected:

        const int                                 c_nID;
    };
}
#endif