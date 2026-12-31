#ifndef __TKB_LIBRARY_BASEWIDGET_CSCROLLAREA_H__
#define __TKB_LIBRARY_BASEWIDGET_CSCROLLAREA_H__

#include <QtWidgets/qscrollarea.h>
#include <UiEvent/CEventWidgetT.h>
#include <utils_ui/commonStruct.h>
#include <UiResource/IUiResourceHandler.h>

namespace tkb
{
    class DLL_TRANS_BASEWIDGET CScrollArea : public CEventWidgetT<QScrollArea>, public IUiResourceHandler
    {
        Q_OBJECT
    public:
        CScrollArea(QWidget* parent = nullptr);
        virtual ~CScrollArea();

    protected:
        virtual void paintEvent(QPaintEvent* e) override;
    };
}

#endif // __TKB_LIBRARY_BASEWIDGET_CSCROLLAREA_H__
