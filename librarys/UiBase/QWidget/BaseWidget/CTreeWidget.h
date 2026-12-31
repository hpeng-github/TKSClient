#ifndef __TKB_LIBRARY_BASEWIDGET_CTREEWIDGET_H__
#define __TKB_LIBRARY_BASEWIDGET_CTREEWIDGET_H__

#include <QtWidgets/qtreewidget.h>
#include <UiEvent/CEventWidgetT.h>
#include <utils_ui/commonStruct.h>
#include <UiResource/IUiResourceHandler.h>

namespace tkb
{
    class DLL_TRANS_BASEWIDGET CTreeWidget : public CEventWidgetT<QTreeWidget>, public IUiResourceHandler
    {
        Q_OBJECT
    public:
        CTreeWidget(QWidget* parent = nullptr);
        virtual ~CTreeWidget();

    protected:
    };
}
#endif