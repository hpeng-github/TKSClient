#ifndef __TKB_LIBRARY_BASEWIDGET_CSCROLLBAR_H__
#define __TKB_LIBRARY_BASEWIDGET_CSCROLLBAR_H__

#include <QtWidgets/qscrollbar.h>
#include <UiEvent/CEventWidgetT.h>
#include <utils_ui/commonStruct.h>
#include <UiResource/IUiResourceHandler.h>

namespace tkb
{
    class DLL_TRANS_BASEWIDGET CScrollBar : public CEventWidgetT<QScrollBar>, public IUiResourceHandler
    {
        Q_OBJECT
    public:
        CScrollBar(r_int32 nID, Qt::Orientation ott, QWidget* parent = nullptr);
        virtual ~CScrollBar();

        r_int8 wheelMultiple() const;

    protected Q_SLOTS:
        void slotPressed();
        void slotReleased();
        void slotValueChange(int nValue);
        void slotUserDraging(int nValue);

    protected:
        const r_int32                                       c_nID;
    };

}
#endif