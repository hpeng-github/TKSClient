#ifndef __TKB_LIBRARY_BASEWIDGET_CFRAME_H__
#define __TKB_LIBRARY_BASEWIDGET_CFRAME_H__

#include <QtWidgets/qframe.h>
#include <UiEvent/CEventWidgetT.h>
#include <utils/Func/commonDef.h>
#include <utils_ui/commonStruct.h>
#include <UiResource/IUiResourceHandler.h>

namespace tkb
{
    TK_CLS_PTR_DECL(CFramePrivate)

    class DLL_TRANS_BASEWIDGET CFrame : public CEventWidgetT<QFrame>, public IUiResourceHandler
    {
        Q_OBJECT
        TK_CLS_IMPL_DECL(CFramePrivate, CEventWidgetT<QFrame>)
    public:
        CFrame(QWidget* parent = nullptr);
        virtual ~CFrame();

        virtual bool setActive(bool bActive, bool bForceOnActive = false);

        void setBackgroundColor(tkb::EThemeColor color);
        tkb::EThemeColor backgroundColor() const;

    protected:
        virtual void paintEvent(QPaintEvent* e) override;

        virtual void resetLayout(QSize size);

        bool                       m_bActiveed;
    };
}
#endif