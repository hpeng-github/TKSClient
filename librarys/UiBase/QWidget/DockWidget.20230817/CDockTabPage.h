#ifndef __LKB_LIBRARY_CUSTOMWIDGET_CDOCKTABPAGE_H__
#define __LKB_LIBRARY_CUSTOMWIDGET_CDOCKTABPAGE_H__

#include "IDockStruct.h"
#include <utils_ui/commonDef.h>

namespace LKB
{
    // 前项声明
    class CDockTabPagePrivate;
    using CDockTabPagePrivatePtr = boost::shared_ptr<CDockTabPagePrivate>;

    class CTextWidget;
    class IDockPreview;
    class CDockContainer;
    class IDockableWidget;

    class DLL_TRANS_DOCKWIDGET CDockTabPage : public IDockFrame
    {
        Q_OBJECT
    private:
        CDockTabPagePrivatePtr impl;
        friend class CDockTabPagePrivate;
    public:
        CDockTabPage(int nPanelGroupID, FAlign align, QWidget* parent = NULL);
        virtual ~CDockTabPage();
        
        virtual bool setActive(bool bActive, bool bForceOnActive = false) override;

        void setDockableWidget(IDockableWidget* pWidget);
        IDockableWidget* dockableWidget() const;

        void setDockContainer(CDockContainer* pContainer);
        CDockPanel* dockPanel() const;
        CDockContainer* dockContainer() const;

        void setIndex(int nIndex);
        void setTabControlActive(bool bActive);

        void updateStyle();
        void moveDragging(int nLeft);
        int getTabLeft() const;
        int getTabRight() const;
        int getTabWidth() const;

    protected:
        virtual bool event(QEvent* e) override;
        virtual void resizeEvent(QResizeEvent* e) override;
        virtual void resetLayout(QSize size) override;
        virtual void paintEvent(QPaintEvent* e) override;

        virtual void mouseMoveEvent(QMouseEvent* e) override;
        virtual void mousePressEvent(QMouseEvent* e) override;
        virtual void mouseReleaseEvent(QMouseEvent* e) override;

        void moveTab(QMouseEvent* e);
        void saveDragStartPosition(const QPoint& gblPoint);

        bool isDraggingState(EDragState eState) const;
        bool startDragging(EDragState eState = EDGS_Widget_Dragging);
        IDockPreview* createDockPreview(bool bOpaque);

        QRect getTabRect() const;
        QString getFontKey() const;
        QString getHeaderTitle() const;
    };
}
#endif