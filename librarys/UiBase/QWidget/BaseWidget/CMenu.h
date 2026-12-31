#ifndef __TKB_LIBRARY_BASEWIDGET_CMENU_H__
#define __TKB_LIBRARY_BASEWIDGET_CMENU_H__

#include <QtWidgets/qmenu.h>
#include <UiEvent/CEventWidgetT.h>
#include <utils_ui/commonStruct.h>
#include <UiResource/IUiResourceHandler.h>

namespace tkb
{
    class DLL_TRANS_BASEWIDGET CMenu : public CEventWidgetT<QMenu>, public IUiResourceHandler
    {
        Q_OBJECT
    public:
        CMenu(QWidget* parent = nullptr);
        CMenu(const QString& qsTitle, QWidget* parent = nullptr);
        virtual ~CMenu();

    protected:
        virtual void paintEvent(QPaintEvent* e) override;
    };
}

#endif // __TKB_LIBRARY_BASEWIDGET_CMENU_H__
