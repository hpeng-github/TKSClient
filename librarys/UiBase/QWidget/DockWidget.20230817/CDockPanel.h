#ifndef __LKB_LIBRARY_CUSTOMWIDGET_CDOCKPANEL_H__
#define __LKB_LIBRARY_CUSTOMWIDGET_CDOCKPANEL_H__

#include "IDockStruct.h"

namespace LKB
{
    // 前项声明
    class IDockPreview;
    class CDockSplitter;
    class CDockContainer;
    class IDockableWidget;

    class DLL_TRANS_DOCKWIDGET CDockPanel : public IDockWidget
    {
        Q_OBJECT
    public:
        CDockPanel(int nPanelGroupID, Qt::Orientation ott, QWidget* parent = NULL);
        virtual ~CDockPanel();

        int activeCounter() const;
        int dockContainerCount() const;
        int visibleDockContainerCount() const;

        bool isFloating() const;
        bool isInFrontOf(CDockPanel* pPanel);

        EDockAreaStates allowStates() const;
        void setAllowStates(EDockAreaStates states);

        QSplitter* rootSplitter() const;
        IDockPreview* dockPreview() const;

        void removeDockableWidget(IDockableWidget* pWidget);
        void removeDockContainer(CDockContainer* pDockContainer);
        void addDockContainer(CDockContainer* pDockContainer, EDockAreaState state = EArea_CenterDock);
        void transferWidget(QWidget* pWidget, EDockAreaState eState, CDockContainer* pTargetContainer);
        CDockContainer* topLevelDockContainer() const;
        CDockContainer* dockContainer(int nIndex) const;
        CDockContainer* dockContainerAt(const QPoint& ptGlobal) const;
        CDockContainer* addDockableWidget(IDockableWidget* pWidget, EDockAreaState eState, CDockContainer* pContainer = NULL);

        IDockableWidget* topLevelDockableWidget() const;

        QList<CDockContainer*> visibleDockContainers() const;
        QList<IDockableWidget*> dockableWidgets() const;
        QList<IDockableWidget*> visibleDockableWidgets() const;

        void dropPreviewWidget(IDockPreview* pPreview, const QPoint& ptTarget);

    Q_SIGNALS:
        void sigDockContainerAdded();
        void sigContainerViewToggled(CDockContainer* pContainer, bool bVisible);

    protected Q_SLOTS:
        void slotDockDockViewToggled(bool bVisible);

    protected:
        virtual bool event(QEvent* e) override;

        virtual bool handleEvent(int nEventID, int nSenderID, int nIntParam, QString qsParam, void* pParam) override;

        void onVisibleDockContainerCountChanged();

        void addContainer(CDockContainer* pDockContainer, EDockAreaState state);
        void insertWidgetIntoSplitter(QSplitter* pSplitter, QWidget* pWidget, bool bAppend);
        void addDockContainersToList(const QList<CDockContainer*> containers);
        void appendDockContainers(const QList<CDockContainer*> containers);
        void moveToPanel(QWidget* pWidget, EDockAreaState state);
        void moveToNewContainer(QWidget* pWidget, CDockContainer* pTargetConatiner, EDockAreaState state);
        void moveIntoCenterOfContainer(QWidget* pWidget, CDockContainer* pTargetConatiner);

        void dropIntoPanel(IDockPreview* pPreview, EDockAreaState eState);
        void dropIntoContainer(IDockPreview* pPreview, CDockContainer* pConatiner, EDockAreaState eState);
        void dropIntoContainerOfCenter(IDockPreview* pPreview, CDockContainer* pConatiner);

        void createRootSplitter();
        CDockSplitter* newSplitter(Qt::Orientation orientation, QWidget* parent = NULL);

        CDockContainer* addWidgetToPanel(IDockableWidget* pWidget, EDockAreaState state);
        CDockContainer* addWidgetToContainer(IDockableWidget* pWidget, CDockContainer* pDockContainer, EDockAreaState state);
        QList<CDockContainer*> openedDockContainers() const;

        int                                                     m_nActiveCounter;
        int                                                     m_nVisibleDockContainerCount;
        bool                                                    m_bFloating;
        EDockAreaStates                                         m_areaStates;
        QSplitter*                                              m_pRootSplitter;
        CDockContainer*                                         m_pTopDockContainer;
        QGridLayout*                                            m_pLayout;
        QList<CDockContainer*>                                  m_dockContainers;
    };
}
#endif