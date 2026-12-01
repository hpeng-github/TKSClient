/*
 * dockwidget预览
**/

#ifndef __LKB_LIBRARY_CUSTOMWIDGET_CDOCKPREVIEW_H__
#define __LKB_LIBRARY_CUSTOMWIDGET_CDOCKPREVIEW_H__

#include "CDockDef.h"
#include <UiEvent/CEventWidgetT.h>
#include <utils_ui/commonStruct.h>
#include <UiResource/IUiResourceHandler.h>
#include <QWidget/BaseWidget/CWidget.h>

namespace LKB
{
    // 前项声明
    class CDockPanel;
    class CDockContainer;
    class IDockableWidget;

    class IDockPreview : public CWidget
    {
    public:
        IDockPreview(int nPanelGroupID, QWidget* parent = NULL);
        virtual ~IDockPreview();

        /**
         * Starts floating.
         * This function should get called typically from a mouse press event
         * handler
        **/
        virtual void startDragging(const QPoint& dragStartPos, const QSize& size, EDragState eState) = 0;

        /**
         * Moves the widget to a new position relative to the position given when
         * startFloating() was called.
         * This function should be called from a mouse mouve event handler to
         * move the floating widget on mouse move events.
        **/
        virtual void moveDragging() = 0;

        /**
         * Tells the widget that to finish dragging if the mouse is released.
         * This function should be called from a mouse release event handler
         * to finish the dragging
        **/
        virtual void finishDragging() = 0;

        virtual void updateWindowTitle();
        virtual void setDockableWidget(IDockableWidget* pWidget);
        virtual void setDockContainer(CDockContainer* pContainer);

        virtual CDockPanel* dockPanel() const;
        virtual IDockableWidget* topLevelDockableWidget() const;

        void hideAndDeleteLater();

        void setState(EDragState eState);
        bool isState(EDragState eState) const;

    protected:
        int                         m_nPanelGroupID;
        EDragState                  m_eDraggState;
        QPoint                      m_dragStartMousePosition;
        CDockPanel*                 m_pTopPanel;
    };

    class DLL_TRANS_DOCKWIDGET CDockPreview : public IDockPreview
    {
        Q_OBJECT
    public:
        CDockPreview(int nPanelGroupID, QWidget* parent = NULL);
        virtual ~CDockPreview();

        virtual void startDragging(const QPoint& dragStartPos, const QSize& size, EDragState eState);
        virtual void moveDragging();
        virtual void finishDragging();

        virtual void updateWindowTitle() override;
        virtual void setDockableWidget(IDockableWidget* pWidget) override;
        virtual void setDockContainer(CDockContainer* pContainer) override;

        virtual CDockPanel* dockPanel() const override;
        virtual IDockableWidget* topLevelDockableWidget() const override;

    protected:
#if (QT_VERSION < QT_VERSION_CHECK(6, 0, 0))
        virtual bool nativeEvent(const QByteArray& eventType, void* message, long* result) override;
#else
        virtual bool nativeEvent(const QByteArray& eventType, void* message, qintptr* result) override;
#endif

        void handleEscapeKey();
        void titleMouseReleaseEvent();
        void updateBerth(const QPoint& glbPos);
        void reflectCurrentWidget(IDockableWidget* pWidget);

        CDockPanel*                            m_pDockPanel;
    };

    /*
     * 半透明
    **/
    class DLL_TRANS_DOCKWIDGET CDockTranslucentPreview : public IDockPreview
    {
        Q_OBJECT
    public:
        CDockTranslucentPreview(int nPanelGroupID, QWidget* parent = NULL);
        virtual ~CDockTranslucentPreview();

        virtual void startDragging(const QPoint& dragStartPos, const QSize& size, EDragState eState);
        virtual void moveDragging();
        virtual void finishDragging();

        virtual void setDockableWidget(IDockableWidget* pWidget) override;
        virtual void setDockContainer(CDockContainer* pContainer) override;

    private Q_SLOTS:
        /**
         * Cancel non opaque undocking if application becomes inactive
         */
        void onApplicationStateChanged(Qt::ApplicationState state);

    protected:
        virtual void paintEvent(QPaintEvent* e) override;

        void cancelDragging();
        void createDockPreview();
        void updateBerth(const QPoint& ptGlobal);
        void setContentWidget(QWidget* pWidget);

        QPixmap                                  m_contentPreviewPixmap;
        QWidget*                                 m_pContentWidget;
        CDockContainer*                          m_pCurrentContainer;
    };
}
#endif