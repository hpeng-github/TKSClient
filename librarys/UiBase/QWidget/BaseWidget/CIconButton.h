#ifndef __TKB_LIBRARY_BASEWIDGET_CICONBUTTON_H__
#define __TKB_LIBRARY_BASEWIDGET_CICONBUTTON_H__

#include "CPushButton.h"
#include <UiEvent/CEventWidgetT.h>
#include <utils_ui/commonStruct.h>
#include <UiResource/IUiResourceHandler.h>

namespace tkb
{
    class DLL_TRANS_BASEWIDGET CIconButton : public CPushButton
    {
        Q_OBJECT
    public:
        CIconButton(r_int32 nID, EThemeImage eImage, const QString& qsName, QWidget* parent = nullptr);
        virtual ~CIconButton();

        void setImage(EThemeImage eImage);
        void setIconMargin(r_int32 nMargin);
        void setIconColor(EThemeColor eColor);

    protected:
        virtual void paintEvent(QPaintEvent* e) override;

        void drawIcon(QPaintEvent* e);
        void drawText(QPaintEvent* e);

        void init();

        r_int32                                           m_nMargin;
        EThemeImage                                   m_eImage;
        EThemeColor                                     m_eIconColor;
    };
}
#endif