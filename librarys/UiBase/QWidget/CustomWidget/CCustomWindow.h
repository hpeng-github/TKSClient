/**
 *  自定义顶层窗口类
 *  @since: 2022-09-10
 */

#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CCUSTOMWINDOW_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CCUSTOMWINDOW_H__

#include <QWidget/BaseWidget/CWindow.h>

namespace tkb
{
    // 前项声明
    class CJiuGongImage;
    class CSystemButtonBar;
    class CThemeAnimationWidget;

    class DLL_TRANS_CUSTOMWIDGET CCustomWindow : public CWindow
    {
    public:
        CCustomWindow(
            r_int32 nTitleHeight,
            QString qsTitle,
            QString qsWindowIcon,
            QWidget* parent = nullptr,
            Qt::WindowFlags flags = Qt::Window
        );
        virtual ~CCustomWindow();

        virtual bool maximized() const override;
        virtual void showInRect(QRect rt) override;
        virtual void showInScreen(r_int32 nScreenID) override;

        virtual QRect getInnerRect();
        virtual void setInnerRect(QRect rt);

        r_int32 getSystemBarWidth() const;

    protected:
        void leaveEvent(QEvent* e);
        void moveEvent(QMoveEvent* e);
        void showEvent(QShowEvent* e);
        void paintEvent(QPaintEvent* e);
        void resizeEvent(QResizeEvent* e);
        void mouseMoveEvent(QMouseEvent* e);
        void mousePressEvent(QMouseEvent* e);
        void mouseReleaseEvent(QMouseEvent* e);
        void mouseDoubleClickEvent(QMouseEvent* e);

        QRect titleRect() const;
        int hitTestBorder(const QPoint& pt) const;

    protected:
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;

        virtual void resetLayout(QSize sz) override;

        virtual void setWindowNormal();
        virtual void setWindowMaximized();
        virtual void setWindowMinimized();
        virtual void exitWindow();
        virtual void toggleMaximized();
        virtual void themeChangedBW();

        bool handleButtonClicked(r_int32 nSenderID, r_int32 uIntParam, QString qsParam, void* pParam);

        const r_int32                          c_nTitleHeight;
        bool                               m_bMaximized;
        QRect                              m_rtNormal;
        CSystemButtonBar*                  m_pSystemButtonBar;
        CThemeAnimationWidget*             m_pThemeAnimationWidget;

        // 拖动/缩放状态
        bool                               m_bDragging;
        bool                               m_bDragWasMaximized;  // 拖动开始时是否处于最大化状态
        QPoint                             m_ptDragStartGlobal;
        QPoint                             m_ptDragStartGeo;
        int                                m_nResizeDir;      // 0=无, 1-8 见 hitTestBorder
        QRect                              m_rtResizeStart;
        QPoint                             m_ptResizeStartGlobal;
    };
}

#endif
