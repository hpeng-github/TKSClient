#include "IDockableWidget.h"

#include "CAutoHidePanel.h"
#include "CAutoHideSideBar.h"
#include "CAutoHideTab.h"
#include "CDockTabPage.h"

#include <iostream>

#include "IDockPanel.h"
#include "CDockArea.h"
#include "IDockManager.h"
#include "CFloatingPanel.h"
#include "CDockSplitter.h"
#include "CDockComponentsFactory.h"
#include <QtWidgets/qtoolbar.h>



namespace tkb
{
    class IDockableWidgetPrivate
    {
    public:
        IDockableWidgetPrivate(IDockableWidget* _this)
            : impl(_this)
            , m_bClosed(false)
            , m_bFloatingTopLevel(false)
            , m_pWidget(nullptr)
            , m_pLayout(nullptr)
            , m_pToolBar(nullptr)
            , m_pFactory(nullptr)
            , m_pTabWidget(nullptr)
            , m_pScrollArea(nullptr)
            , m_pDockManager(nullptr)
            , m_pDockArea(nullptr)
            , m_pToggleViewAction(nullptr)
            , m_toolBarIconSizeDocked(QSize(16, 16))
            , m_toolBarIconSizeFloating(QSize(24, 24))
            , m_features(Feat_Default)
            , m_toolBarStyleDocked(Qt::ToolButtonIconOnly)
            , m_toolBarStyleFloating(Qt::ToolButtonTextUnderIcon)
            , m_minimumSizeHintMode(IDockableWidget::MinSize_FromDockWidget)
        {

        }

        struct WidgetFactory
        {
            IDockableWidget::FactoryFunc createWidget;
            IDockableWidget::EInsertMode insertMode;
        };

        void setupToolBar()
        {
            m_pToolBar = new QToolBar(impl);
            m_pToolBar->setObjectName("dockWidgetToolBar");
            m_pLayout->insertWidget(0, m_pToolBar);
            m_pToolBar->setIconSize(QSize(16, 16));
            m_pToolBar->toggleViewAction()->setEnabled(false);
            m_pToolBar->toggleViewAction()->setVisible(false);
            impl->connect(impl, SIGNAL(sigTopLevelChanged(bool)), SLOT(slotSetToolbarFloatingStyle(bool)));
        }

        void showDockWidget()
        {
            if (!m_pWidget)
            {
                if (!createWidgetFromFactory())
                {
                    return;
                }
            }

            if (!m_pDockArea)
            {
                CFloatingPanel* pFloatingWidget = new CFloatingPanel(impl);
                // We use the size hint of the content widget to provide a good
                // initial size
                pFloatingWidget->resize(m_pWidget ? m_pWidget->sizeHint() : impl->sizeHint());
                m_pTabWidget->show();
                pFloatingWidget->show();
            }
            else
            {
                m_pDockArea->setCurrentDockWidget(impl);
                m_pDockArea->slotToggleView(true);
                m_pTabWidget->show();
                QSplitter* pSplitter = findParent<QSplitter*>(m_pDockArea);
                while (pSplitter && !pSplitter->isVisible() && !m_pDockArea->isAutoHide())
                {
                    pSplitter->show();
                    pSplitter = findParent<QSplitter*>(pSplitter);
                }

                IDockPanel* pPanel = m_pDockArea->dockPanel();
                if (pPanel->isFloating())
                {
                    CFloatingPanel* pFloatingWidget = findParent<CFloatingPanel*>(pPanel);
                    pFloatingWidget->show();
                }

                // If this widget is pinned and there are no opened dock widgets, unpin the auto hide widget by moving it's contents to parent container
                // While restoring state, opened dock widgets are not valid
                if (pPanel->openedDockWidgets().count() == 0
                    && m_pDockArea->isAutoHide()
                    && !m_pDockManager->isRestoringState())
                {
                    m_pDockArea->autoHidePanel()->moveContentsToParent();
                }
            }
        }

        void hideDockWidget()
        {
            m_pTabWidget->hide();
            updateParentDockArea();

            closeAutoHideDockWidgetsIfNeeded();

            if (m_features.testFlag(Feat_DeleteContent))
            {
                m_pWidget->deleteLater();
                m_pWidget = nullptr;
            }
        }

        void setupScrollArea()
        {
            m_pScrollArea = new QScrollArea(impl);
            m_pScrollArea->setObjectName("dockWidgetScrollArea");
            m_pScrollArea->setWidgetResizable(true);
            m_pLayout->addWidget(m_pScrollArea);
        }

        void updateParentDockArea()
        {
            if (!m_pDockArea)
            {
                return;
            }

            // we don't need to change the current tab if the
            // current dock widget is not the one being sigClosed
            if (m_pDockArea->currentDockWidget() != impl)
            {
                return;
            }

            IDockableWidget* pNextDockWidget = m_pDockArea->nextOpenDockWidget(impl);
            if (pNextDockWidget)
            {
                m_pDockArea->setCurrentDockWidget(pNextDockWidget);
            }
            else
            {
                m_pDockArea->hideAreaWithNoVisibleContent();
            }
        }

        bool createWidgetFromFactory()
        {
            if (!m_features.testFlag(Feat_DeleteContent))
            {
                return false;
            }

            if (!m_pFactory)
            {
                return false;
            }

            QWidget* pWidget = m_pFactory->createWidget(impl);
            if (!pWidget)
            {
                return false;
            }

            impl->setWidget(pWidget, m_pFactory->insertMode);
            return true;
        }

        void closeAutoHideDockWidgetsIfNeeded()
        {
            IDockPanel* pPanel = impl->dockPanel();
            if (!pPanel)
            {
                return;
            }

            if (impl->dockManager()->isRestoringState())
            {
                return;
            }

            if (!pPanel->openedDockWidgets().isEmpty())
            {
                return;
            }

            for (CAutoHidePanel* pAutoHideWidget : pPanel->autoHideWidgets())
            {
                IDockableWidget* pDockWidget = pAutoHideWidget->dockWidget();
                if (pDockWidget == impl)
                {
                    continue;
                }

                pDockWidget->slotToggleView(false);
            }
        }

        IDockableWidget*                              impl;
        bool                                      m_bClosed;
        bool                                      m_bFloatingTopLevel;
        QSize                                     m_toolBarIconSizeDocked;
        QSize                                     m_toolBarIconSizeFloating;
        Qt::ToolButtonStyle                       m_toolBarStyleDocked;
        Qt::ToolButtonStyle                       m_toolBarStyleFloating;
        EDockFeatures           m_features;
        IDockableWidget::EMinimumSizeHintMode         m_minimumSizeHintMode;
        QWidget*                                  m_pWidget;
        QAction*                                  m_pToggleViewAction;
        QToolBar*                                 m_pToolBar;
        QBoxLayout*                               m_pLayout;
        QScrollArea*                              m_pScrollArea;
        WidgetFactory*                            m_pFactory;
        CDockTabPage*                             m_pTabWidget;
        CDockArea*                           m_pDockArea;
        IDockManager*                        m_pDockManager;
        QPointer<CAutoHideTab>                    m_sideTabWidget;
        QList<QAction*>                           m_titleBarActions;
    };
    // class IDockableWidgetPrivate


    /************************************************************************/
    /* class IDockableWidget                                                    */
    /************************************************************************/
    IDockableWidget::IDockableWidget(const QString& qsTitle, QWidget* parent)
        : Super(parent)
    {
        impl = boost::make_shared<IDockableWidgetPrivate>(this);
        impl->m_pLayout = new QBoxLayout(QBoxLayout::TopToBottom);
        impl->m_pLayout->setContentsMargins(0, 0, 0, 0);
        impl->m_pLayout->setSpacing(0);
        setLayout(impl->m_pLayout);
        setWindowTitle(qsTitle);
        setObjectName(qsTitle);

        impl->m_pTabWidget = componentsFactory()->createDockWidgetTab(this);

        impl->m_pToggleViewAction = new QAction(qsTitle, this);
        impl->m_pToggleViewAction->setCheckable(true);
        connect(impl->m_pToggleViewAction, SIGNAL(triggered(bool)), this, SLOT(slotToggleView(bool)));
        slotSetToolbarFloatingStyle(false);

        if (CDockConfig::testAttribute(Attr_FocusHighlight))
        {
            setFocusPolicy(Qt::ClickFocus);
        }
    }

    IDockableWidget::~IDockableWidget()
    {

    }

    void IDockableWidget::setToggleViewActionChecked(bool bChecked)
    {
        QAction* pAction = impl->m_pToggleViewAction;
        pAction->blockSignals(true);
        pAction->setChecked(bChecked);
        pAction->blockSignals(false);
    }

    void IDockableWidget::setWidget(QWidget* pWidget, EInsertMode insertMode)
    {
        if (impl->m_pWidget)
        {
            takeWidget();
        }

        QAbstractScrollArea* pScrollAreaWidget = qobject_cast<QAbstractScrollArea*>(pWidget);
        if (pScrollAreaWidget || Insert_NoScroll == insertMode)
        {
            impl->m_pLayout->addWidget(pWidget);
            if (pScrollAreaWidget && pScrollAreaWidget->viewport())
            {
                pScrollAreaWidget->viewport()->setProperty("dockWidgetContent", true);
            }
        }
        else
        {
            impl->setupScrollArea();
            impl->m_pScrollArea->setWidget(pWidget);
        }

        impl->m_pWidget = pWidget;
        impl->m_pWidget->setProperty("dockWidgetContent", true);
    }

    void IDockableWidget::setWidgetFactory(FactoryFunc createWidget, EInsertMode insertMode)
    {
        if (impl->m_pFactory)
        {
            delete impl->m_pFactory;
        }

        impl->m_pFactory = new IDockableWidgetPrivate::WidgetFactory{ createWidget, insertMode };
    }

    QWidget* IDockableWidget::takeWidget()
    {
        QWidget* pWidget = nullptr;
        if (impl->m_pScrollArea)
        {
            impl->m_pLayout->removeWidget(impl->m_pScrollArea);
            pWidget = impl->m_pScrollArea->takeWidget();
            tku::safeDeletePtr(impl->m_pScrollArea);
            impl->m_pWidget = nullptr;
        }
        else if (impl->m_pWidget)
        {
            impl->m_pLayout->removeWidget(impl->m_pWidget);
            pWidget = impl->m_pWidget;
            impl->m_pWidget = nullptr;
        }

        if (pWidget)
        {
            pWidget->setParent(nullptr);
        }
        return pWidget;
    }

    QWidget* IDockableWidget::widget() const
    {
        return impl->m_pWidget;
    }

    CDockTabPage* IDockableWidget::tabWidget() const
    {
        return impl->m_pTabWidget;
    }

    CAutoHidePanel* IDockableWidget::autoHidePanel() const
    {
        if (!impl->m_pDockArea)
        {
            return nullptr;
        }

        return impl->m_pDockArea->autoHidePanel();
    }

    void IDockableWidget::setFeatures(EDockFeatures fts)
    {
        if (impl->m_features == fts)
        {
            return;
        }

        impl->m_features = fts;
        Q_EMIT sigFeaturesChanged(impl->m_features);
        impl->m_pTabWidget->updateDockWidgetFeatures();
        CDockArea* pDockArea = dockArea();
        if (pDockArea)
        {
            pDockArea->updateDockWidgetFeatures();
        }
    }

    void IDockableWidget::setFeature(EDockFeature flag, bool bOn)
    {
        EDockFeatures fts = features();
        setFlag(fts, flag, bOn);
        setFeatures(fts);
    }

    EDockFeatures IDockableWidget::features() const
    {
        return impl->m_features;
    }

    IDockManager* IDockableWidget::dockManager() const
    {
        return impl->m_pDockManager;
    }

    void IDockableWidget::setDockManager(IDockManager* pDockManager)
    {
        impl->m_pDockManager = pDockManager;
    }

    IDockPanel* IDockableWidget::dockPanel() const
    {
        if (impl->m_pDockArea)
        {
            return impl->m_pDockArea->dockPanel();
        }
        else
        {
            return nullptr;
        }
    }

    CFloatingPanel* IDockableWidget::floatingPanel() const
    {
        IDockPanel* pDockPanel = dockPanel();
        return pDockPanel ? pDockPanel->floatingWidget() : nullptr;
    }

    CDockArea* IDockableWidget::dockArea() const
    {
        return impl->m_pDockArea;
    }

    CAutoHideTab* IDockableWidget::sideTabWidget() const
    {
        return impl->m_sideTabWidget;
    }

    void IDockableWidget::setSideTabWidget(CAutoHideTab* pSideTab) const
    {
        impl->m_sideTabWidget = pSideTab;
    }

    bool IDockableWidget::isAutoHide() const
    {
        return !impl->m_sideTabWidget.isNull();
    }

    ESideBarLocation IDockableWidget::autoHideLocation() const
    {
        return isAutoHide() ? autoHidePanel()->sideBarLocation() : SB_None;
    }

    bool IDockableWidget::isFloating() const
    {
        if (!isInFloatingContainer())
        {
            return false;
        }

        return dockPanel()->topLevelDockWidget() == this;
    }

    bool IDockableWidget::isInFloatingContainer() const
    {
        IDockPanel* pDockPanel = dockPanel();
        if (!pDockPanel)
        {
            return false;
        }

        if (!pDockPanel->isFloating())
        {
            return false;
        }

        return true;
    }

    bool IDockableWidget::isClosed() const
    {
        return impl->m_bClosed;
    }

    QAction* IDockableWidget::toggleViewAction() const
    {
        return impl->m_pToggleViewAction;
    }

    void IDockableWidget::setToggleViewActionMode(EToggleViewActionMode eMode)
    {
        if (Toggle_Toggle == eMode)
        {
            impl->m_pToggleViewAction->setCheckable(true);
            impl->m_pToggleViewAction->setIcon(QIcon());
        }
        else
        {
            impl->m_pToggleViewAction->setCheckable(false);
            impl->m_pToggleViewAction->setIcon(impl->m_pTabWidget->icon());
        }
    }

    void IDockableWidget::setMinimumSizeHintMode(EMinimumSizeHintMode eMode)
    {
        impl->m_minimumSizeHintMode = eMode;
    }

    IDockableWidget::EMinimumSizeHintMode IDockableWidget::minimumSizeHintMode() const
    {
        return impl->m_minimumSizeHintMode;
    }

    bool IDockableWidget::isCentralWidget() const
    {
        return dockManager()->centralWidget() == this;
    }

    void IDockableWidget::slotToggleView(bool bOpen)
    {
        // If the toggle view action mode is Toggle_Show, then bOpen is always
        // true if the sender is the toggle view action
        QAction* pSender = qobject_cast<QAction*>(sender());
        if (pSender == impl->m_pToggleViewAction
            && !impl->m_pToggleViewAction->isCheckable())
        {
            bOpen = true;
        }

        // If the dock widget state is different, then we really need to toggle
        // the state. If we are in the right state, then we simply make this
        // dock widget the current dock widget
        CAutoHidePanel* pAutoHidePanel = autoHidePanel();
        if (impl->m_bClosed != !bOpen)
        {
            toggleViewInternal(bOpen);
        }
        else if (bOpen && impl->m_pDockArea && !pAutoHidePanel)
        {
            slotRaise();
        }

        if (bOpen && pAutoHidePanel)
        {
            pAutoHidePanel->collapseView(false);
        }
    }

    void IDockableWidget::toggleViewInternal(bool bOpen)
    {
        IDockPanel* pDockPanel = dockPanel();
        IDockableWidget* pTopLevelDockWidgetBefore = pDockPanel ? pDockPanel->topLevelDockWidget() : nullptr;

        impl->m_bClosed = !bOpen;

        if (bOpen)
        {
            impl->showDockWidget();
        }
        else
        {
            impl->hideDockWidget();
        }

        impl->m_pToggleViewAction->blockSignals(true);
        impl->m_pToggleViewAction->setChecked(bOpen);
        impl->m_pToggleViewAction->blockSignals(false);
        if (impl->m_pDockArea)
        {
            impl->m_pDockArea->toggleDockWidgetView(this, bOpen);
        }

        if (impl->m_pDockArea->isAutoHide())
        {
            impl->m_pDockArea->autoHidePanel()->toggleView(bOpen);
        }

        if (bOpen && pTopLevelDockWidgetBefore)
        {
            IDockableWidget::emitTopLevelEventForWidget(pTopLevelDockWidgetBefore, false);
        }

        // Here we need to call the dockPanel() function again, because if
        // this dock widget was unassigned before the call to showDockWidget() then
        // it has a dock container now
        pDockPanel = dockPanel();
        IDockableWidget* pTopLevelDockWidgetAfter = pDockPanel ? pDockPanel->topLevelDockWidget() : nullptr;
        IDockableWidget::emitTopLevelEventForWidget(pTopLevelDockWidgetAfter, true);
        CFloatingPanel* pFloatingContainer = pDockPanel ? pDockPanel->floatingWidget() : nullptr;
        if (pFloatingContainer)
        {
            pFloatingContainer->updateWindowTitle();
        }

        if (!bOpen)
        {
            Q_EMIT sigClosed();
        }
        Q_EMIT sigViewToggled(bOpen);
    }

    void IDockableWidget::setDockArea(CDockArea* pDockArea)
    {
        impl->m_pDockArea = pDockArea;
        impl->m_pToggleViewAction->setChecked(pDockArea != nullptr && !isClosed());
        setParent(pDockArea);
    }

    void IDockableWidget::saveState(QXmlStreamWriter& s) const
    {
        s.writeStartElement("pWidget");
        s.writeAttribute("Name", objectName());
        s.writeAttribute("m_bClosed", QString::number(impl->m_bClosed ? 1 : 0));
        s.writeEndElement();
    }

    void IDockableWidget::flagAsUnassigned()
    {
        impl->m_bClosed = true;
        setParent(impl->m_pDockManager);
        setVisible(false);
        setDockArea(nullptr);
        tabWidget()->setParent(this);
    }

    bool IDockableWidget::event(QEvent* e)
    {
        switch (e->type())
        {
        case QEvent::Hide:
            Q_EMIT sigVisibilityChanged(false);
            break;

        case QEvent::Show:
            Q_EMIT sigVisibilityChanged(geometry().right() >= 0 && geometry().bottom() >= 0);
            break;

        case QEvent::WindowTitleChange:
            {
                const QString qsTitle = windowTitle();
                if (impl->m_pTabWidget)
                {
                    impl->m_pTabWidget->setText(qsTitle);
                }
                if (impl->m_sideTabWidget)
                {
                    impl->m_sideTabWidget->setText(qsTitle);
                }
                if (impl->m_pToggleViewAction)
                {
                    impl->m_pToggleViewAction->setText(qsTitle);
                }
                if (impl->m_pDockArea)
                {
                    impl->m_pDockArea->markTitleBarMenuOutdated();//update tabs menu
                }

                CFloatingPanel* pFloatingWidget = floatingPanel();
                if (pFloatingWidget)
                {
                    pFloatingWidget->updateWindowTitle();
                }
                Q_EMIT sigTitleChanged(qsTitle);
            }
            break;

        default:
            break;
        }

        return Super::event(e);
    }


#ifndef QT_NO_TOOLTIP
    void IDockableWidget::setTabToolTip(const QString& qsText)
    {
        if (impl->m_pTabWidget)
        {
            impl->m_pTabWidget->setToolTip(qsText);
        }
        if (impl->m_pToggleViewAction)
        {
            impl->m_pToggleViewAction->setToolTip(qsText);
        }
        if (impl->m_pDockArea)
        {
            impl->m_pDockArea->markTitleBarMenuOutdated();//update tabs menu
        }
    }
#endif

    void IDockableWidget::setIcon(const QIcon& icon)
    {
        impl->m_pTabWidget->setIcon(icon);

        if (impl->m_sideTabWidget)
        {
            impl->m_sideTabWidget->setIcon(icon);
        }

        if (!impl->m_pToggleViewAction->isCheckable())
        {
            impl->m_pToggleViewAction->setIcon(icon);
        }
    }

    QIcon IDockableWidget::icon() const
    {
        return impl->m_pTabWidget->icon();
    }

    QToolBar* IDockableWidget::toolBar() const
    {
        return impl->m_pToolBar;
    }

    QToolBar* IDockableWidget::createDefaultToolBar()
    {
        if (!impl->m_pToolBar)
        {
            impl->setupToolBar();
        }

        return impl->m_pToolBar;
    }

    void IDockableWidget::setToolBar(QToolBar* pToolBar)
    {
        if (impl->m_pToolBar)
        {
            tku::safeDeletePtr(impl->m_pToolBar);
        }

        impl->m_pToolBar = pToolBar;
        impl->m_pLayout->insertWidget(0, impl->m_pToolBar);
        this->connect(this, SIGNAL(sigTopLevelChanged(bool)), SLOT(slotSetToolbarFloatingStyle(bool)));
        slotSetToolbarFloatingStyle(isFloating());
    }

    void IDockableWidget::setToolBarStyle(Qt::ToolButtonStyle style, EWidgetState state)
    {
        if (State_Floating == state)
        {
            impl->m_toolBarStyleFloating = style;
        }
        else
        {
            impl->m_toolBarStyleDocked = style;
        }

        slotSetToolbarFloatingStyle(isFloating());
    }

    Qt::ToolButtonStyle IDockableWidget::toolBarStyle(EWidgetState state) const
    {
        if (State_Floating == state)
        {
            return impl->m_toolBarStyleFloating;
        }
        else
        {
            return impl->m_toolBarStyleDocked;
        }
    }

    void IDockableWidget::setToolBarIconSize(const QSize& iconSize, EWidgetState state)
    {
        if (State_Floating == state)
        {
            impl->m_toolBarIconSizeFloating = iconSize;
        }
        else
        {
            impl->m_toolBarIconSizeDocked = iconSize;
        }

        slotSetToolbarFloatingStyle(isFloating());
    }

    QSize IDockableWidget::toolBarIconSize(EWidgetState state) const
    {
        if (State_Floating == state)
        {
            return impl->m_toolBarIconSizeFloating;
        }
        else
        {
            return impl->m_toolBarIconSizeDocked;
        }
    }

    void IDockableWidget::slotSetToolbarFloatingStyle(bool bFloating)
    {
        if (!impl->m_pToolBar)
        {
            return;
        }

        QSize iconSize = bFloating ? impl->m_toolBarIconSizeFloating : impl->m_toolBarIconSizeDocked;
        if (iconSize != impl->m_pToolBar->iconSize())
        {
            impl->m_pToolBar->setIconSize(iconSize);
        }

        Qt::ToolButtonStyle buttonStyle = bFloating ? impl->m_toolBarStyleFloating : impl->m_toolBarStyleDocked;
        if (buttonStyle != impl->m_pToolBar->toolButtonStyle())
        {
            impl->m_pToolBar->setToolButtonStyle(buttonStyle);
        }
    }

    void IDockableWidget::emitTopLevelEventForWidget(IDockableWidget* pTopLevelDockWidget, bool bFloating)
    {
        if (pTopLevelDockWidget)
        {
            pTopLevelDockWidget->dockArea()->updateTitleBarVisibility();
            pTopLevelDockWidget->emitTopLevelChanged(bFloating);
        }
    }

    void IDockableWidget::emitTopLevelChanged(bool bFloating)
    {
        if (bFloating != impl->m_bFloatingTopLevel)
        {
            impl->m_bFloatingTopLevel = bFloating;
            Q_EMIT sigTopLevelChanged(impl->m_bFloatingTopLevel);
        }
    }

    void IDockableWidget::setClosedState(bool m_bClosed)
    {
        impl->m_bClosed = m_bClosed;
    }

    QSize IDockableWidget::minimumSizeHint() const
    {
        if (!impl->m_pWidget)
        {
            return QSize(60, 40);
        }

        switch (impl->m_minimumSizeHintMode)
        {
        case MinSize_FromDockWidget: return QSize(60, 40);
        case MinSize_FromContent: return impl->m_pWidget->minimumSizeHint();
        case MinSize_FromDockWidgetMinSize: return minimumSize();
        case MinSize_FromContentMinSize: return impl->m_pWidget->minimumSize();
        }

        return impl->m_pWidget->minimumSizeHint();
    }

    void IDockableWidget::slotSetFloating()
    {
        if (isClosed())
        {
            return;
        }

        if (this->isAutoHide())
        {
            dockArea()->slotSetFloating();
        }
        else
        {
            impl->m_pTabWidget->slotDetachDockWidget();
        }
    }

    void IDockableWidget::slotDeleteDockWidget()
    {
        IDockManager* pDockManager = dockManager();
        if (pDockManager)
        {
            pDockManager->removeDockWidget(this);
        }
        deleteLater();
        impl->m_bClosed = true;
    }

    void IDockableWidget::slotCloseDockWidget()
    {
        closeDockWidgetInternal(true);
    }

    void IDockableWidget::slotRequestCloseDockWidget()
    {
        if (features().testFlag(Feat_DeleteOnClose)
            || features().testFlag(Feat_CustomClose))
        {
            closeDockWidgetInternal(false);
        }
        else
        {
            slotToggleView(false);
        }
    }

    bool IDockableWidget::closeDockWidgetInternal(bool bForceClose)
    {
        if (!bForceClose)
        {
            Q_EMIT sigCloseRequested();
        }

        if (!bForceClose && features().testFlag(Feat_CustomClose))
        {
            return false;
        }

        if (features().testFlag(Feat_DeleteOnClose))
        {
            // If the dock widget is floating, then we check if we also need to
            // delete the floating widget
            if (isFloating())
            {
                CFloatingPanel* pFloatingWidget = findParent<CFloatingPanel*>(this);
                if (pFloatingWidget->dockWidgets().count() == 1)
                {
                    pFloatingWidget->deleteLater();
                }
                else
                {
                    pFloatingWidget->hide();
                }
            }
            if (impl->m_pDockArea && impl->m_pDockArea->isAutoHide())
            {
                impl->m_pDockArea->autoHidePanel()->cleanupAndDelete();
            }
            slotDeleteDockWidget();
            Q_EMIT sigClosed();
        }
        else
        {
            slotToggleView(false);
        }

        return true;
    }

    void IDockableWidget::setTitleBarActions(QList<QAction*> actions)
    {
        impl->m_titleBarActions = actions;
    }

    QList<QAction*> IDockableWidget::titleBarActions() const
    {
        return impl->m_titleBarActions;
    }

    void IDockableWidget::slotShowFullScreen()
    {
        if (isFloating())
        {
            dockPanel()->floatingWidget()->showFullScreen();
        }
        else
        {
            Super::showFullScreen();
        }
    }

    void IDockableWidget::slotShowNormal()
    {
        if (isFloating())
        {
            dockPanel()->floatingWidget()->showNormal();
        }
        else
        {
            Super::showNormal();
        }
    }

    bool IDockableWidget::isFullScreen() const
    {
        if (isFloating())
        {
            return dockPanel()->floatingWidget()->isFullScreen();
        }
        else
        {
            return Super::isFullScreen();
        }
    }

    void IDockableWidget::slotSetAsCurrentTab()
    {
        if (impl->m_pDockArea && !isClosed())
        {
            impl->m_pDockArea->setCurrentDockWidget(this);
        }
    }

    bool IDockableWidget::isTabbed() const
    {
        return impl->m_pDockArea && (impl->m_pDockArea->openDockWidgetsCount() > 1);
    }

    bool IDockableWidget::isCurrentTab() const
    {
        return impl->m_pDockArea && (impl->m_pDockArea->currentDockWidget() == this);
    }

    void IDockableWidget::slotRaise()
    {
        if (isClosed())
        {
            return;
        }

        slotSetAsCurrentTab();
        if (isInFloatingContainer())
        {
            QWidget* pFloatingWindow = window();
            pFloatingWindow->raise();
            pFloatingWindow->activateWindow();
        }
    }

    void IDockableWidget::slotSetAutoHide(bool bEnable, ESideBarLocation location, r_int32 nIndex)
    {
        if (!CDockConfig::testAutoHideFlag(AutoHide_Enabled))
        {
            return;
        }

        // Do nothing if nothing changes
        if (bEnable == isAutoHide() && location == autoHideLocation())
        {
            return;
        }

        CDockArea* pDockArea = dockArea();

        if (!bEnable)
        {
            pDockArea->slotSetAutoHide(false);
        }
        else if (isAutoHide())
        {
            autoHidePanel()->moveToNewSideBarLocation(location);
        }
        else
        {
            ESideBarLocation area = (SB_None == location) ? pDockArea->slotCalculateSideTabBarArea() : location;
            dockPanel()->createAutoHidePanel(area, this, nIndex);
        }
    }

    void IDockableWidget::slotToggleAutoHide(ESideBarLocation location)
    {
        if (!CDockConfig::testAutoHideFlag(AutoHide_Enabled))
        {
            return;
        }

        slotSetAutoHide(!isAutoHide(), location);
    }
} // namespace tkb
// EOF IDockableWidget.cpp