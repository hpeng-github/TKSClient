/**
 *  主窗口
 *  @since: 20220910
 */

#ifndef __TKB_LIBRARY_BASEWIDGET_CWINDOW_H__
#define __TKB_LIBRARY_BASEWIDGET_CWINDOW_H__

#include <UiEvent/CEventWidgetT.h>
#include <utils_ui/commonStruct.h>
#include <UiResource/IUiResourceHandler.h>
#include <QtWidgets/qmainwindow.h>

namespace tkb
{
    static const r_int32 WINDOW_DEFULAT_WIDTH = 1000;
    static const r_int32 WINDOW_DEFULAT_HEIGHT = 600;

    class DLL_TRANS_BASEWIDGET CWindow : public CEventWidgetT<QMainWindow>, public IUiResourceHandler
    {
    private:
        using Super = CEventWidgetT<QMainWindow>;

    public:
        CWindow(QWidget* parent = nullptr, Qt::WindowFlags flags = Qt::Window);
        virtual ~CWindow();

        virtual bool maximized() const;
        virtual void showInRect(QRect rect);
        virtual void showInScreen(r_int32 nScreenID);

        void setIcon(const QString& qsIcon);
        void setTitle(const QString& qsTitle);

        bool shown() const;
        r_int32 currentScreen() const;

    protected:
        void showEvent(QShowEvent* e);
        void hideEvent(QHideEvent* e);
        void paintEvent(QPaintEvent* e);
        void resizeEvent(QResizeEvent* e);

    protected:
        virtual void themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd) override;
        virtual void scaleChanged() override;
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;

        virtual void resetLayout(QSize sz);

        QRect confirmRectInScreen(const QRect& rt, r_int32 nMagin = 0) const;

        bool                                     m_bShown;
        QString                                  m_qsIcon;
    };
}

#endif
