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
        CIconButton(int nID, EThemeImage eImage, const QString& qsName, QWidget* parent = nullptr);
        virtual ~CIconButton();

        void setImage(EThemeImage eImage);
        void setIconMargin(int nMargin);

    protected:
        virtual void paintEvent(QPaintEvent* e) override;

        void drawIcon(QPaintEvent* e);
        void drawText(QPaintEvent* e);

        void init();

        int                                           m_nMargin;
        EThemeImage                                   m_eImage;
    };
}
#endif