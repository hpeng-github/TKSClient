#ifndef __LKB_LIBRARY_CUSTOMWIDGET_CDOCKCONTAINER_H__
#define __LKB_LIBRARY_CUSTOMWIDGET_CDOCKCONTAINER_H__

#include "CDockDef.h"
#include "IDockStruct.h"

QT_BEGIN_NAMESPACE
class QStackedLayout;
QT_END_NAMESPACE

namespace LKB
{
    // 前项声明
    class CDockContainerPrivate;
    using CDockContainerPrivatePtr = boost::shared_ptr<CDockContainerPrivate>;

    class CDockPanel;
    class CDockContainer;
    class IDockableWidget;
    class CDockTabControl;

    // CDockContainer
    class DLL_TRANS_DOCKWIDGET CDockContainer : public IDockFrame
    {
        Q_OBJECT
    private:
        CDockContainerPrivatePtr impl;
        friend class CDockContainerPrivate;
    public:
        CDockContainer(int nGroupID, QWidget* parent = NULL);
        virtual ~CDockContainer();

        void updateTitleBarVisibility();

        int currentIndex() const;
        int indexOf(IDockableWidget* pWidget);
        void setCurrentIndex(int nIndex);

        int widgetsCount() const;
        int visibleWidgetsCount() const;
        bool isCentralConatiner() const;
        QList<IDockableWidget*> dockableWidgets() const;
        QList<IDockableWidget*> visibleDockableWidgets() const;

        //QAbstractButton* titleBarButton(TitleBarButton btn) const;
        //void setTitleBarButtonVisiable(TitleBarButton btn, bool bVisiable);

        EDockAreaStates allowedStates() const;
        void setAllowedStates(EDockAreaStates states);

        void removeDockableWidget(IDockableWidget* pWidget);
        void setCurrentDockableWidget(IDockableWidget* pWidget);
        void addDockableWidget(IDockableWidget* pWidget, bool bActivate = true);
        void insertDockableWidget(int nIndex, IDockableWidget* pWidget, bool bActivate = true);

        QRect tabControlGeometry();
        EDockFeatures features(bool bBitwiseAnd = true) const;

        CDockPanel* dockPanel() const;
        CDockTabControl* tabControl();
        IDockableWidget* currentDockableWidget() const;
        IDockableWidget* dockableWidget(int nIndex) const;
        IDockableWidget* nextDockableWidget(IDockableWidget* pWidget) const;

    Q_SIGNALS:
        void sigViewToggled(bool bVisible);

    protected:
        virtual bool handleEvent(int nEventID, int nSenderID, int nIntParam, QString qsParam, void* pParam) override;

        void createUi();
        void updateMinimumSizeHint();
        void hideWithNoVisibleContent();
    };
}
#endif