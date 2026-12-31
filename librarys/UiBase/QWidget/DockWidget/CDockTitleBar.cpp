#include "CDockTitleBar.h"


#include "CFloatingPanel.h"
#include "CFloatingDragPreview.h"
#include "CDockArea.h"
#include "CDockOverlay.h"
#include "IDockManager.h"
#include "IDockableWidget.h"
#include "CDockTabPage.h"
#include "CDockTabBar.h"
#include "CDockComponentsFactory.h"
#include "CDockFocusController.h"
#include "CElidingLabel.h"
#include "CAutoHidePanel.h"

#include <iostream>

#include <utils_ui/commonFunc.h>
#include <QtWidgets/qtoolbutton.h>
#include <QtWidgets/qmenu.h>

namespace tkb
{
    static const char* const LocationProperty = "location";

    /************************************************************************/
    /* class CTitleBarButton                                                */
    /************************************************************************/
    CTitleBarButton::CTitleBarButton(bool showInTitleBar, QWidget* parent)
        : Super(parent)
        , m_bShowInTitleBar(showInTitleBar)
        , m_bHideWhenDisabled(CDockConfig::testAttribute(Attr_AreaHideDisabledBtns))
    {
        setFocusPolicy(Qt::NoFocus);
    }

    void CTitleBarButton::setVisible(bool bVisible)
    {
        // 'bVisible' can stay 'true' if and only if this button is configured to generally bVisible:
        bVisible = bVisible && m_bShowInTitleBar;

        // 'bVisible' can stay 'true' unless: this button is configured to be invisible when it is disabled and it is currently disabled:
        if (bVisible && m_bHideWhenDisabled)
        {
            bVisible = isEnabled();
        }

        Super::setVisible(bVisible);
    }


    void CTitleBarButton::setShowInTitleBar(bool bShow)
    {
        m_bShowInTitleBar = bShow;
        if (!bShow)
        {
            setVisible(false);
        }
    }

    bool CTitleBarButton::event(QEvent* e)
    {
        if (QEvent::EnabledChange == e->type() && m_bHideWhenDisabled)
        {
            // force setVisible() call 
            // Calling setVisible() directly here doesn't work well when button is expected to be shown first time
            QMetaObject::invokeMethod(this, "setVisible", Qt::QueuedConnection, Q_ARG(bool, isEnabled()));
        }

        return Super::event(e);
    }


    /************************************************************************/
    /* class CSpacerWidget                                                  */
    /************************************************************************/
    CSpacerWidget::CSpacerWidget(QWidget* parent /*= 0*/)
        : Super("spacer_widget", parent)
    {
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setStyleSheet("border: none; background: none;");
    }


    /************************************************************************/
    /* class CDockTitleBarPrivate                                           */
    /************************************************************************/
    class CDockTitleBarPrivate
    {
    public:
        CDockTitleBarPrivate(CDockTitleBar* _this)
            : impl(_this)
            , m_pLayout(nullptr)
            , m_pTabBar(nullptr)
            , m_pDockArea(nullptr)
            , m_pFloatingWidget(nullptr)
            , m_pAutoHideTitleLabel(nullptr)
            , m_bMenuOutdated(true)
            , m_eDragState(Drag_Inactive)
        {

        }

        virtual ~CDockTitleBarPrivate()
        {
            tkb::safeDeletePtr(m_pCloseButton);
            tkb::safeDeletePtr(m_pTabsMenuButton);
            tkb::safeDeletePtr(m_pUndockButton);
        }

        CDockTitleBar*                          impl;
        bool                                    m_bMenuOutdated;
        QPoint                                  m_ptDragStartMouse;
        EDragState                              m_eDragState;
                                                
        QMenu*                                  m_pTabsMenu;
        QBoxLayout*                             m_pLayout;
        CElidingLabel*                          m_pAutoHideTitleLabel;
        CDockTabBar*                        m_pTabBar;
        CDockArea*                         m_pDockArea;
        IFloatingWidget*                        m_pFloatingWidget;
                                                
        QPointer<CTitleBarButton>               m_pTabsMenuButton;
        QPointer<CTitleBarButton>               m_pAutoHideButton;
        QPointer<CTitleBarButton>               m_pUndockButton;
        QPointer<CTitleBarButton>               m_pCloseButton;
        QList<QToolButton*>                     m_dockWidgetActionsButtons;


        void createButtons()
        {
            QSizePolicy buttonSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);

            // Tabs menu button
            m_pTabsMenuButton = new CTitleBarButton(CDockConfig::testAttribute(Attr_AreaTabsMenuBtn));
            m_pTabsMenuButton->setObjectName("tabsMenuButton");
            m_pTabsMenuButton->setAutoRaise(true);
            m_pTabsMenuButton->setPopupMode(QToolButton::InstantPopup);
            setButtonIcon(m_pTabsMenuButton, QStyle::SP_TitleBarUnshadeButton, Icon_ContainerMenu);
            m_pTabsMenu = new QMenu(m_pTabsMenuButton);
#ifndef QT_NO_TOOLTIP
            m_pTabsMenu->setToolTipsVisible(true);
#endif
            impl->connect(m_pTabsMenu, SIGNAL(aboutToShow()), SLOT(slotTabsMenuAboutToShow()));
            m_pTabsMenuButton->setMenu(m_pTabsMenu);
            tkb::setToolTip(m_pTabsMenuButton, QObject::tr("List All Tabs"));
            m_pTabsMenuButton->setSizePolicy(buttonSizePolicy);
            m_pLayout->addWidget(m_pTabsMenuButton, 0);
            impl->connect(m_pTabsMenuButton->menu(), SIGNAL(triggered(QAction*)),
                SLOT(slotTabsMenuActionTriggered(QAction*)));

            // Undock button
            m_pUndockButton = new CTitleBarButton(CDockConfig::testAttribute(Attr_AreaUndockBtn));
            m_pUndockButton->setObjectName("detachGroupButton");
            m_pUndockButton->setAutoRaise(true);
            tkb::setToolTip(m_pUndockButton, QObject::tr("Detach qsGroup"));
            setButtonIcon(m_pUndockButton, QStyle::SP_TitleBarNormalButton, Icon_ContainerUndock);
            m_pUndockButton->setSizePolicy(buttonSizePolicy);
            m_pLayout->addWidget(m_pUndockButton, 0);
            impl->connect(m_pUndockButton, SIGNAL(clicked()), SLOT(slotUndockButtonClicked()));

            // AutoHide Button
            const bool bAutoHideEnabled = CDockConfig::testAutoHideFlag(AutoHide_Enabled);
            m_pAutoHideButton = new CTitleBarButton(CDockConfig::testAutoHideFlag(AutoHide_AreaHasBtn) && bAutoHideEnabled);
            m_pAutoHideButton->setObjectName("dockAreaAutoHideButton");
            m_pAutoHideButton->setAutoRaise(true);
            tkb::setToolTip(m_pAutoHideButton, impl->titleBarButtonToolTip(Btn_AutoHide));
            setButtonIcon(m_pAutoHideButton, QStyle::SP_DialogOkButton, Icon_AutoHide);
            m_pAutoHideButton->setSizePolicy(buttonSizePolicy);
            m_pAutoHideButton->setCheckable(CDockConfig::testAutoHideFlag(AutoHide_BtnCheckable));
            m_pAutoHideButton->setChecked(false);
            m_pLayout->addWidget(m_pAutoHideButton, 0);
            impl->connect(m_pAutoHideButton, SIGNAL(clicked()), SLOT(slotAutoHideButtonClicked()));

            // Close button
            m_pCloseButton = new CTitleBarButton(CDockConfig::testAttribute(Attr_AreaCloseBtn));
            m_pCloseButton->setObjectName("dockAreaCloseButton");
            m_pCloseButton->setAutoRaise(true);
            setButtonIcon(m_pCloseButton, QStyle::SP_TitleBarCloseButton, Icon_AreaClose);
            tkb::setToolTip(m_pCloseButton, impl->titleBarButtonToolTip(Btn_Close));
            m_pCloseButton->setSizePolicy(buttonSizePolicy);
            m_pCloseButton->setIconSize(QSize(16, 16));
            m_pLayout->addWidget(m_pCloseButton, 0);
            impl->connect(m_pCloseButton, SIGNAL(clicked()), SLOT(slotCloseButtonClicked()));
        }

        void createAutoHideTitleLabel()
        {
            m_pAutoHideTitleLabel = new CElidingLabel("");
            m_pAutoHideTitleLabel->setObjectName("autoHideTitleLabel");
            m_pLayout->addWidget(m_pAutoHideTitleLabel);
        }

        void createTabBar()
        {
            m_pTabBar = componentsFactory()->createDockAreaTabBar(m_pDockArea);
            m_pTabBar->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
            m_pLayout->addWidget(m_pTabBar);
            impl->connect(m_pTabBar, SIGNAL(sigTabClosed(r_int32)), SLOT(markTabsMenuOutdated()));
            impl->connect(m_pTabBar, SIGNAL(sigTabOpened(r_int32)), SLOT(markTabsMenuOutdated()));
            impl->connect(m_pTabBar, SIGNAL(sigTabInserted(r_int32)), SLOT(markTabsMenuOutdated()));
            impl->connect(m_pTabBar, SIGNAL(sigRemovingTab(r_int32)), SLOT(markTabsMenuOutdated()));
            impl->connect(m_pTabBar, SIGNAL(sigTabMoved(r_int32, r_int32)), SLOT(markTabsMenuOutdated()));
            impl->connect(m_pTabBar, SIGNAL(sigCurrentChanged(r_int32)), SLOT(slotCurrentTabChanged(r_int32)));
            impl->connect(m_pTabBar, SIGNAL(sigTabBarClicked(r_int32)), SIGNAL(sigTabBarClicked(r_int32)));
            impl->connect(m_pTabBar, SIGNAL(sigElidedChanged(bool)), SLOT(markTabsMenuOutdated()));
        }

        IDockManager* dockManager() const
        {
            return m_pDockArea->dockManager();
        }

        bool isDraggingState(EDragState eState) const
        {
            return m_eDragState == eState;
        }

        void startFloating(const QPoint& ptOffset)
        {
            if (m_pDockArea->autoHidePanel())
            {
                m_pDockArea->autoHidePanel()->hide();
            }
            m_pFloatingWidget = makeAreaFloating(ptOffset, Drag_WidgetDragging);
            qApp->postEvent(m_pDockArea, new QEvent((QEvent::Type)DockedWidgetDragStartEvent));
        }

        IFloatingWidget* makeAreaFloating(const QPoint& ptOffset, EDragState eState)
        {
            m_eDragState = eState;
            QSize sz = m_pDockArea->size();
            bool bCreateFloatingPanel = (Drag_WidgetDragging != eState);
            CFloatingPanel* pFloatingPanel = nullptr;
            IFloatingWidget* pFloatingWidget;
            if (bCreateFloatingPanel)
            {
                if (m_pDockArea->autoHidePanel())
                {
                    m_pDockArea->autoHidePanel()->cleanupAndDelete();
                }
                pFloatingPanel = new CFloatingPanel(m_pDockArea);
                pFloatingWidget = pFloatingPanel;
            }
            else
            {
                CFloatingDragPreview* pPreview = new CFloatingDragPreview(m_pDockArea);
                QObject::connect(pPreview, &CFloatingDragPreview::sigDraggingCanceled, [=]()
                    {
                        m_eDragState = Drag_Inactive;
                    });
                pFloatingWidget = pPreview;
            }

            m_pFloatingWidget->startFloating(ptOffset, sz, m_eDragState, nullptr);
            if (pFloatingPanel)
            {
                IDockableWidget* pTopLevelDockWidget = pFloatingPanel->topLevelDockWidget();
                if (pTopLevelDockWidget)
                {
                    pTopLevelDockWidget->emitTopLevelChanged(true);
                }
            }

            return pFloatingWidget;
        }

        QAction* createAutoHideToAction(const QString& qsTitle, ESideBarLocation location, QMenu* pMenu)
        {
            QAction* pAction = pMenu->addAction(qsTitle);
            pAction->setProperty("location", location);
            QObject::connect(pAction, &QAction::triggered, impl, &CDockTitleBar::slotAutoHideToActionClicked);
            return pAction;
        }
    }; // class CDockTitleBarPrivate


    /************************************************************************/
    /* class CDockTitleBar                                                  */
    /************************************************************************/
    CDockTitleBar::CDockTitleBar(CDockArea* parent)
        : Super(parent)
    {
        impl = boost::make_shared<CDockTitleBarPrivate>(this);
        impl->m_pDockArea = parent;

        setObjectName("dockAreaTitleBar");
        impl->m_pLayout = new QBoxLayout(QBoxLayout::LeftToRight);
        impl->m_pLayout->setContentsMargins(0, 0, 0, 0);
        impl->m_pLayout->setSpacing(0);
        setLayout(impl->m_pLayout);
        setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

        impl->createTabBar();
        impl->createAutoHideTitleLabel();
        impl->m_pAutoHideTitleLabel->setVisible(false); // Default hidden
        impl->m_pLayout->addWidget(new CSpacerWidget(this));
        impl->createButtons();

        setFocusPolicy(Qt::NoFocus);
    }

    CDockTitleBar::~CDockTitleBar()
    {

    }

    CDockTabBar* CDockTitleBar::tabBar() const
    {
        return impl->m_pTabBar;
    }

    void CDockTitleBar::markTabsMenuOutdated()
    {
        if (CDockConfig::testAttribute(Attr_AreaDynamicTabsMenu))
        {
            bool bHasElidedTabTitle = false;
            for (r_int32 i = 0; i < impl->m_pTabBar->count(); ++i)
            {
                if (!impl->m_pTabBar->isTabOpen(i))
                {
                    continue;
                }

                CDockTabPage* pTab = impl->m_pTabBar->tab(i);
                if (pTab->isTitleElided())
                {
                    bHasElidedTabTitle = true;
                    break;
                }
            }

            bool bVisible = (bHasElidedTabTitle && (impl->m_pTabBar->count() > 1));
            QMetaObject::invokeMethod(impl->m_pTabsMenuButton, "setVisible", Qt::QueuedConnection, Q_ARG(bool, bVisible));
        }
        impl->m_bMenuOutdated = true;
    }

    void CDockTitleBar::slotTabsMenuAboutToShow()
    {
        if (!impl->m_bMenuOutdated)
        {
            return;
        }

        QMenu* pMenu = impl->m_pTabsMenuButton->menu();
        pMenu->clear();
        for (r_int32 i = 0; i < impl->m_pTabBar->count(); ++i)
        {
            if (!impl->m_pTabBar->isTabOpen(i))
            {
                continue;
            }
            CDockTabPage* pTab = impl->m_pTabBar->tab(i);
            QAction* pAction = pMenu->addAction(pTab->icon(), pTab->text());
            tkb::setToolTip(pAction, pTab->toolTip());
            pAction->setData(i);
        }

        impl->m_bMenuOutdated = false;
    }

    void CDockTitleBar::slotCloseButtonClicked()
    {
        if (CDockConfig::testAutoHideFlag(AutoHide_CloseCollapses)
            && impl->m_pDockArea->autoHidePanel())
        {
            impl->m_pDockArea->autoHidePanel()->collapseView(true);
        }
        else if (CDockConfig::testAttribute(Attr_AreaCloseClosesTab))
        {
            impl->m_pTabBar->slotCloseTab(impl->m_pTabBar->currentIndex());
        }
        else
        {
            impl->m_pDockArea->slotCloseArea();
        }
    }

    void CDockTitleBar::slotUndockButtonClicked()
    {
        if (impl->m_pDockArea->features().testFlag(Feat_Floatable))
        {
            impl->makeAreaFloating(mapFromGlobal(QCursor::pos()), Drag_Inactive);
        }
    }

    void CDockTitleBar::slotTabsMenuActionTriggered(QAction* pAction)
    {
        r_int32 nIndex = pAction->data().toInt();
        impl->m_pTabBar->slotSetCurrentIndex(nIndex);
        Q_EMIT sigTabBarClicked(nIndex);
    }

    void CDockTitleBar::updateDockWidgetActionsButtons()
    {
        CDockTabPage* pTab = impl->m_pTabBar->currentTab();
        if (!pTab)
        {
            return;
        }

        IDockableWidget* pDockWidget = pTab->dockWidget();
        if (!impl->m_dockWidgetActionsButtons.isEmpty())
        {
            for (QToolButton* pButton : impl->m_dockWidgetActionsButtons)
            {
                impl->m_pLayout->removeWidget(pButton);
                delete pButton;
            }
            impl->m_dockWidgetActionsButtons.clear();
        }

        QList<QAction*> actions = pDockWidget->titleBarActions();
        if (actions.isEmpty())
        {
            return;
        }

        r_int32 nInsertIndex = indexOf(impl->m_pTabsMenuButton);
        for (QAction* pAction : actions)
        {
            CTitleBarButton* pButton = new CTitleBarButton(true, this);
            pButton->setDefaultAction(pAction);
            pButton->setAutoRaise(true);
            pButton->setPopupMode(QToolButton::InstantPopup);
            pButton->setObjectName(pAction->objectName());
            impl->m_pLayout->insertWidget(nInsertIndex++, pButton, 0);
            impl->m_dockWidgetActionsButtons.append(pButton);
        }
    }

    void CDockTitleBar::slotCurrentTabChanged(r_int32 nIndex)
    {
        if (nIndex < 0)
        {
            return;
        }

        if (CDockConfig::testAttribute(Attr_AreaCloseClosesTab))
        {
            IDockableWidget* pDockWidget = impl->m_pTabBar->tab(nIndex)->dockWidget();
            impl->m_pCloseButton->setEnabled(pDockWidget->features().testFlag(Feat_Closable));
        }

        updateDockWidgetActionsButtons();
    }

    void CDockTitleBar::slotAutoHideButtonClicked()
    {
        if (CDockConfig::testAutoHideFlag(AutoHide_BtnTogglesArea)
            || qApp->keyboardModifiers().testFlag(Qt::ControlModifier))
        {
            impl->m_pDockArea->slotToggleAutoHide();
        }
        else
        {
            impl->m_pDockArea->currentDockWidget()->slotToggleAutoHide();
        }
    }

    void CDockTitleBar::slotAutoHideDockAreaActionClicked()
    {
        impl->m_pDockArea->slotToggleAutoHide();
    }

    void CDockTitleBar::slotAutoHideToActionClicked()
    {
        r_int32 location = sender()->property(LocationProperty).toInt();
        impl->m_pDockArea->slotToggleAutoHide((ESideBarLocation)location);
    }

    CTitleBarButton* CDockTitleBar::button(ETitleBarButtonID which) const
    {
        switch (which)
        {
        case Btn_TabsMenu: return impl->m_pTabsMenuButton;
        case Btn_Undock: return impl->m_pUndockButton;
        case Btn_Close: return impl->m_pCloseButton;
        case Btn_AutoHide: return impl->m_pAutoHideButton;
        default:
            return nullptr;
        }
    }

    CElidingLabel* CDockTitleBar::autoHideTitleLabel() const
    {
        return impl->m_pAutoHideTitleLabel;
    }

    void CDockTitleBar::setVisible(bool bVisible)
    {
        Super::setVisible(bVisible);
        markTabsMenuOutdated();
    }

    void CDockTitleBar::mousePressEvent(QMouseEvent* e)
    {
        if (e->button() == Qt::LeftButton)
        {
            e->accept();
            impl->m_ptDragStartMouse = e->pos();
            impl->m_eDragState = Drag_MousePressed;

            if (CDockConfig::testAttribute(Attr_FocusHighlight))
            {
                impl->dockManager()->dockFocusController()->setDockWidgetTabFocused(impl->m_pTabBar->currentTab());
            }
            return;
        }
        Super::mousePressEvent(e);
    }

    void CDockTitleBar::mouseReleaseEvent(QMouseEvent* e)
    {
        if (e->button() == Qt::LeftButton)
        {
            e->accept();
            EDragState CurrentDragState = impl->m_eDragState;
            impl->m_ptDragStartMouse = QPoint();
            impl->m_eDragState = Drag_Inactive;
            if (Drag_WidgetDragging == CurrentDragState)
            {
                impl->m_pFloatingWidget->finishDragging();
            }

            return;
        }
        Super::mouseReleaseEvent(e);
    }

    void CDockTitleBar::mouseMoveEvent(QMouseEvent* e)
    {
        Super::mouseMoveEvent(e);
        if (!(e->buttons() & Qt::LeftButton) || impl->isDraggingState(Drag_Inactive))
        {
            impl->m_eDragState = Drag_Inactive;
            return;
        }

        // move floating window
        if (impl->isDraggingState(Drag_WidgetDragging))
        {
            impl->m_pFloatingWidget->moveFloating();
            return;
        }

        // If this is the last dock area in a floating dock container it does not make
        // sense to move it to a new floating widget and leave this one
        // empty
        if (impl->m_pDockArea->dockPanel()->isFloating()
            && impl->m_pDockArea->dockPanel()->visibleDockAreaCount() == 1
            && !impl->m_pDockArea->isAutoHide())
        {
            return;
        }

        // If one single dock widget in this area is not floatable then the whole
        // area is not floatable
        // We can create the floating drag preview if the dock widget is movable
        EDockFeatures features = impl->m_pDockArea->features();
        if (!features.testFlag(Feat_Floatable) && !(features.testFlag(Feat_Movable)))
        {
            return;
        }

        r_int32 nDragDistance = (impl->m_ptDragStartMouse - e->pos()).manhattanLength();
        if (nDragDistance >= IDockManager::startDragDistance())
        {
            impl->startFloating(impl->m_ptDragStartMouse);
            CDockOverlay* pOverlay = impl->m_pDockArea->dockManager()->areaOverlay();
            pOverlay->setAllowedAreas(Area_Outer);
        }

        return;
    }

    void CDockTitleBar::mouseDoubleClickEvent(QMouseEvent* e)
    {
        // If this is the last dock area in a dock container it does not make
        // sense to move it to a new floating widget and leave this one
        // empty
        if (impl->m_pDockArea->dockPanel()->isFloating()
            && impl->m_pDockArea->dockPanel()->dockAreaCount() == 1)
        {
            return;
        }

        if (!impl->m_pDockArea->features().testFlag(Feat_Floatable))
        {
            return;
        }

        impl->makeAreaFloating(e->pos(), Drag_Inactive);
    }

    void CDockTitleBar::setAreaFloating()
    {
        // If this is the last dock area in a dock container it does not make
        // sense to move it to a new floating widget and leave this one
        // empty.
        IDockPanel* pDockPanel = impl->m_pDockArea->dockPanel();
        if (pDockPanel->isFloating() && pDockPanel->dockAreaCount() == 1
            && !impl->m_pDockArea->isAutoHide())
        {
            return;
        }

        if (!impl->m_pDockArea->features().testFlag(Feat_Floatable))
        {
            return;
        }

        impl->makeAreaFloating(mapFromGlobal(QCursor::pos()), Drag_Inactive);
    }

    void CDockTitleBar::contextMenuEvent(QContextMenuEvent* e)
    {
        e->accept();
        if (impl->isDraggingState(Drag_WidgetDragging))
        {
            return;
        }

        const bool bAutoHide = impl->m_pDockArea->isAutoHide();
        const bool bTopLevelArea = impl->m_pDockArea->isTopLevelArea();
        QAction* pAction;
        QMenu pMenu(this);
        if (!bTopLevelArea)
        {
            pAction = pMenu.addAction(bAutoHide ? tr("Detach") : tr("Detach qsGroup"), this, SLOT(slotUndockButtonClicked()));
            pAction->setEnabled(impl->m_pDockArea->features().testFlag(Feat_Floatable));
            if (CDockConfig::testAutoHideFlag(AutoHide_Enabled))
            {
                pAction = pMenu.addAction(bAutoHide ? tr("Unpin (Dock)") : tr("Pin qsGroup"), this, SLOT(slotAutoHideDockAreaActionClicked()));
                bool bAreaIsPinnable = impl->m_pDockArea->features().testFlag(Feat_Pinnable);
                pAction->setEnabled(bAreaIsPinnable);

                if (!bAutoHide)
                {
                    QMenu* pSubMenu = pMenu.addMenu(tr("Pin qsGroup To..."));
                    pSubMenu->setEnabled(bAreaIsPinnable);
                    impl->createAutoHideToAction(tr("Top"), SB_Top, pSubMenu);
                    impl->createAutoHideToAction(tr("Left"), SB_Left, pSubMenu);
                    impl->createAutoHideToAction(tr("Right"), SB_Right, pSubMenu);
                    impl->createAutoHideToAction(tr("Bottom"), SB_Bottom, pSubMenu);
                }
            }
            pMenu.addSeparator();
        }
        pAction = pMenu.addAction(bAutoHide ? tr("Close") : tr("Close qsGroup"), this, SLOT(slotCloseButtonClicked()));
        pAction->setEnabled(impl->m_pDockArea->features().testFlag(Feat_Closable));
        if (!bAutoHide && !bTopLevelArea)
        {
            pAction = pMenu.addAction(tr("Close Other Groups"), impl->m_pDockArea, SLOT(slotCloseOtherAreas()));
        }
        pMenu.exec(e->globalPos());
    }

    void CDockTitleBar::insertWidget(r_int32 nIndex, QWidget* pWidget)
    {
        impl->m_pLayout->insertWidget(nIndex, pWidget);
    }

    r_int32 CDockTitleBar::indexOf(QWidget* pWidget) const
    {
        return impl->m_pLayout->indexOf(pWidget);
    }

    QString CDockTitleBar::titleBarButtonToolTip(ETitleBarButtonID btn) const
    {
        switch (btn)
        {
        case Btn_AutoHide:
            {
                if (impl->m_pDockArea->isAutoHide())
                {
                    return tr("Unpin (Dock)");
                }

                if (CDockConfig::testAutoHideFlag(AutoHide_BtnTogglesArea))
                {
                    return tr("Pin qsGroup");
                }
                else
                {
                    return tr("Pin Active Tab (Press Ctrl to Pin qsGroup)");
                }
            }
            break;

        case Btn_Close:
            {
                if (impl->m_pDockArea->isAutoHide())
                {
                    return tr("Close");
                }

                if (CDockConfig::testAttribute(Attr_AreaCloseClosesTab))
                {
                    return tr("Close Active Tab");
                }
                else
                {
                    return tr("Close qsGroup");
                }
            }
            break;

        default:
            break;
        }

        return QString();
    }
} // namespace tkb
// EOF CDockTitleBar.cpp
