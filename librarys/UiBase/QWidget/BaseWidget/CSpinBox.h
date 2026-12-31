#ifndef __TKB_LIBRARY_BASEWIDGET_CSPINBOX_H__
#define __TKB_LIBRARY_BASEWIDGET_CSPINBOX_H__

#include <QtWidgets/qspinbox.h>
#include <UiEvent/CEventWidgetT.h>
#include <utils_ui/commonStruct.h>
#include <UiResource/IUiResourceHandler.h>

namespace tkb
{
    class DLL_TRANS_BASEWIDGET CSpinBox : public CEventWidgetT<QSpinBox>, public IUiResourceHandler
    {
        Q_OBJECT
    public:
        CSpinBox(QWidget* parent = nullptr);
        virtual ~CSpinBox();

    protected:
        virtual void paintEvent(QPaintEvent* e) override;
    };
}

#endif // __TKB_LIBRARY_BASEWIDGET_CSPINBOX_H__
