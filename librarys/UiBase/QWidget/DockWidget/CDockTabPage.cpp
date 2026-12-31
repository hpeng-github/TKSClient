#include "CDockTabPage.h"

#include "CAutoHidePanel.h"
#include "CFloatingDragPreview.h"
#include "CElidingLabel.h"


#include "IDockableWidget.h"
#include "CDockArea.h"
#include "CFloatingPanel.h"
#include "CDockOverlay.h"
#include "IDockManager.h"
#include "CDockFocusController.h"
#include <QtWidgets/qtoolbutton.h>
#include <QtWidgets/qmenu.h>


namespace tkb
{
    static const char* const LocationProperty = "location";

    /************************************************************************/
    /* class CDockTabPagePrivate                                            */
    /************************************************************************/
    class CDockTabPagePrivate
    {
    public:
        CDockTabPagePrivate(CDockTabPage* _this)
            : impl(_this)
            , m_pDockWidget(nullptr)
            , m_pIconLabel(nullptr)
            , m_pTitleLabel(nullptr)
            , m_pDockArea(nullptr)
            , m_pFloatingWidget(nullptr)
            , m_pCloseButton(nullptr)
            , m_pIconTextSpacer(nullptr)
            , m_bActiveTab(false)
            , m_eDragState(Drag_Inactive)
        {

        }

        void createLayout()
        {
            m_pTitleLabel = new CElidingLabel();
            m_pTitleLabel->setElideMode(Qt::ElideRight);
            m_pTitleLabel->setText(m_pDockWidget->windowTitle());
            m_pTitleLabel->setObjectName("dockWidgetTabLabel");
            m_pTitleLabel->setAlignment(Qt::AlignCenter);
            impl->connect(m_pTitleLabel, SIGNAL(sigElidedChanged(bool)), SIGNAL(sigElidedChanged(bool)));


            m_pCloseButton = createCloseButton();
            m_pCloseButton->setObjectName("tabCloseButton");
            setButtonIcon(m_pCloseButton, QStyle::SP_TitleBarCloseButton, Icon_Close);
            m_pCloseButton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
            m_pCloseButton->setFocusPolicy(Qt::NoFocus);
            updateCloseButtonSizePolicy();
            tkb::setToolTip(m_pCloseButton, QObject::tr("Close Tab"));
            impl->connect(m_pCloseButton, SIGNAL(clicked()), SIGNAL(sigCloseRequested()));

            QFontMetrics fm(m_pTitleLabel->font());
            r_int32 nSpacing = qRound(fm.height() / 4.0);

            // Fill the layout
            QBoxLayout* pLayout = new QBoxLayout(QBoxLayout::LeftToRight);
            pLayout->setContentsMargins(2 * nSpacing, 0, 0, 0);
            pLayout->setSpacing(0);
            impl->setLayout(pLayout);
            pLayout->addWidget(m_pTitleLabel, 1);
            pLayout->addSpacing(nSpacing);
            pLayout->addWidget(m_pCloseButton);
            pLayout->addSpacing(qRound(nSpacing * 4.0 / 3.0));
            pLayout->setAlignment(Qt::AlignCenter);

            m_pTitleLabel->setVisible(true);
        }

        void moveTab(QMouseEvent* e)
        {
            e->accept();
            QPoint nDistance = globalPositionOf(e) - m_globalDragStartMousePosition;
            nDistance.setY(0);
            QPoint ptTarget = nDistance + m_tabDragStartPosition;
            ptTarget.rx() = qMax(ptTarget.x(), 0);
            ptTarget.rx() = qMin(impl->parentWidget()->rect().right() - impl->width() + 1, ptTarget.rx());
            impl->move(ptTarget);
            impl->raise();
        }

        bool isDraggingState(EDragState dragState) const
        {
            return m_eDragState == dragState;
        }

        bool startFloating(EDragState eDraggingState = Drag_WidgetDragging)
        {
            IDockPanel* pDockPanel = m_pDockWidget->dockPanel();
            TK_PRINT("isFloating " << pDockPanel->isFloating());
            TK_PRINT("areaCount " << pDockPanel->dockAreaCount());
            TK_PRINT("widgetCount " << m_pDockWidget->dockArea()->dockWidgetsCount());
            // if this is the last dock widget inside of this floating widget,
            // then it does not make any sense, to make it floating because
            // it is already floating
            if (pDockPanel->isFloating()
                && (pDockPanel->visibleDockAreaCount() == 1)
                && (m_pDockWidget->dockArea()->dockWidgetsCount() == 1))
            {
                return false;
            }

            TK_PRINT("startFloating");
            m_eDragState = eDraggingState;
            IFloatingWidget* pFloatingWidget = nullptr;
            bool bCreateContainer = (Drag_WidgetDragging != eDraggingState);

            // If section widget has multiple tabs, we take only one tab
            // If it has only one single tab, we can move the complete
            // dock area into floating widget
            QSize size;
            if (m_pDockArea->dockWidgetsCount() > 1)
            {
                pFloatingWidget = createFloatingWidget(m_pDockWidget, bCreateContainer);
                size = m_pDockWidget->size();
            }
            else
            {
                pFloatingWidget = createFloatingWidget(m_pDockArea, bCreateContainer);
                size = m_pDockArea->size();
            }

            if (Drag_WidgetDragging == eDraggingState)
            {
                pFloatingWidget->startFloating(m_dragStartMousePosition, size, Drag_WidgetDragging, impl);
                IDockManager* pDockManager = m_pDockWidget->dockManager();
                CDockOverlay* pOverlay = pDockManager->areaOverlay();
                pOverlay->setAllowedAreas(Area_Outer);
                m_pFloatingWidget = pFloatingWidget;
                qApp->postEvent(m_pDockWidget, new QEvent((QEvent::Type)DockedWidgetDragStartEvent));
            }
            else
            {
                pFloatingWidget->startFloating(m_dragStartMousePosition, size, Drag_Inactive, nullptr);
            }

            return true;
        }

        QAbstractButton* createCloseButton() const
        {
            if (CDockConfig::testAttribute(Attr_TabCloseIsTool))
            {
                QToolButton* pButton = new QToolButton();
                pButton->setAutoRaise(true);
                return pButton;
            }
            else
            {
                return new QPushButton();
            }
        }

        void updateCloseButtonVisibility(bool bActive)
        {
            bool bDockWidgetClosable = m_pDockWidget->features().testFlag(Feat_Closable);
            bool bActiveTabHasCloseButton = CDockConfig::testAttribute(Attr_ActiveTabClose);
            bool bAllTabsHaveCloseButton = CDockConfig::testAttribute(Attr_AllTabsClose);
            bool bTabHasCloseButton = (bActiveTabHasCloseButton && bActive) | bAllTabsHaveCloseButton;
            m_pCloseButton->setVisible(bDockWidgetClosable && bTabHasCloseButton);
        }

        void updateCloseButtonSizePolicy()
        {
            EDockFeatures fts = m_pDockWidget->features();
            QSizePolicy sizePolicy = m_pCloseButton->sizePolicy();
            sizePolicy.setRetainSizeWhenHidden(fts.testFlag(Feat_Closable)
                && CDockConfig::testAttribute(Attr_KeepTabSizeNoClose));
            m_pCloseButton->setSizePolicy(sizePolicy);
        }

        void saveDragStartMousePosition(const QPoint& ptGlobal)
        {
            m_globalDragStartMousePosition = ptGlobal;
            m_dragStartMousePosition = impl->mapFromGlobal(ptGlobal);
        }

        void updateIcon()
        {
            if (!m_pIconLabel || m_icon.isNull())
            {
                return;
            }

            if (m_iconSize.isValid())
            {
                m_pIconLabel->setPixmap(m_icon.pixmap(m_iconSize));
            }
            else
            {
                m_pIconLabel->setPixmap(m_icon.pixmap(impl->style()->pixelMetric(QStyle::PM_SmallIconSize, nullptr, impl)));
            }
            m_pIconLabel->setVisible(true);
        }

        CDockFocusController* focusController() const
        {
            return m_pDockWidget->dockManager()->dockFocusController();
        }

        QAction* createAutoHideToAction(const QString& qsTitle, ESideBarLocation location, QMenu* pMenu)
        {
            QAction* pAction = pMenu->addAction(qsTitle);
            pAction->setProperty("location", location);
            QObject::connect(pAction, &QAction::triggered, impl, &CDockTabPage::slotAutoHideToActionClicked);
            return pAction;
        }

        template <typename T>
        IFloatingWidget* createFloatingWidget(T* pWidget, bool bCreateContainer)
        {
            if (bCreateContainer)
            {
                return new CFloatingPanel(pWidget);
            }
            else
            {
                CFloatingDragPreview* w = new CFloatingDragPreview(pWidget);
                impl->connect(w, &CFloatingDragPreview::sigDraggingCanceled, [=]()
                    {
                        m_eDragState = Drag_Inactive;
                    });
                return w;
            }
        }

        CDockTabPage*                         impl;
        bool                                  m_bActiveTab;
        QSize                                 m_iconSize;
        QIcon                                 m_icon;
        QPoint                                m_dragStartMousePosition;
        QPoint                                m_tabDragStartPosition;
        QPoint                                m_globalDragStartMousePosition;
        EDragState                            m_eDragState;
        QLabel*                               m_pIconLabel;
        CElidingLabel*                        m_pTitleLabel;
        IDockableWidget*                          m_pDockWidget;
        CDockArea*                       m_pDockArea;
        IFloatingWidget*                      m_pFloatingWidget;
        QAbstractButton*                      m_pCloseButton ;
        QSpacerItem*                          m_pIconTextSpacer;
    };
    // class CDockTabPagePrivate


    /************************************************************************/
    /* class CDockTabPage                                                   */
    /************************************************************************/
    CDockTabPage::CDockTabPage(IDockableWidget* pDockWidget, QWidget* parent) 
        : Super(parent)
    {
        impl = boost::make_shared<CDockTabPagePrivate>(this);
        setAttribute(Qt::WA_NoMousePropagation, true);
        impl->m_pDockWidget = pDockWidget;
        impl->createLayout();
        setFocusPolicy(Qt::NoFocus);
    }

    CDockTabPage::~CDockTabPage()
    {

    }

    void CDockTabPage::mousePressEvent(QMouseEvent* e)
    {
        if (e->button() == Qt::LeftButton)
        {
            e->accept();
            impl->saveDragStartMousePosition(globalPositionOf(e));
            impl->m_eDragState = Drag_MousePressed;
            if (CDockConfig::testAttribute(Attr_FocusHighlight))
            {
                impl->focusController()->setDockWidgetTabPressed(true);
                impl->focusController()->setDockWidgetTabFocused(this);
            }
            Q_EMIT sigClicked();
            return;
        }
        Super::mousePressEvent(e);
    }

    void CDockTabPage::mouseReleaseEvent(QMouseEvent* e)
    {
        if (e->button() == Qt::LeftButton)
        {
            EDragState eCurrentDragState = impl->m_eDragState;
            impl->m_globalDragStartMousePosition = QPoint();
            impl->m_dragStartMousePosition = QPoint();
            impl->m_eDragState = Drag_Inactive;

            switch (eCurrentDragState)
            {
            case Drag_MouseTab:
                // End of tab moving, emit signal
                if (impl->m_pDockArea)
                {
                    e->accept();
                    Q_EMIT sigMoved(globalPositionOf(e));
                }
                break;

            case Drag_WidgetDragging:
                e->accept();
                impl->m_pFloatingWidget->finishDragging();
                break;

            default:
                if (CDockConfig::testAttribute(Attr_FocusHighlight))
                {
                    impl->focusController()->setDockWidgetTabPressed(false);
                }
                break; // do nothing
            }
        }
        else if (e->button() == Qt::MiddleButton)
        {
            if (CDockConfig::testAttribute(Attr_MidClickCloseTab) && impl->m_pDockWidget->features().testFlag(Feat_Closable))
            {
                // Only attempt to close if the mouse is still
                // on top of the widget, to allow the user to cancel.
                if (rect().contains(mapFromGlobal(QCursor::pos())))
                {
                    e->accept();
                    Q_EMIT sigCloseRequested();
                }
            }
        }

        Super::mouseReleaseEvent(e);
    }

    void CDockTabPage::mouseMoveEvent(QMouseEvent* e)
    {
        if (!(e->buttons() & Qt::LeftButton) || impl->isDraggingState(Drag_Inactive))
        {
            impl->m_eDragState = Drag_Inactive;
            Super::mouseMoveEvent(e);
            return;
        }

        // move floating window
        if (impl->isDraggingState(Drag_WidgetDragging))
        {
            impl->m_pFloatingWidget->moveFloating();
            Super::mouseMoveEvent(e);
            return;
        }

        // move tab
        if (impl->isDraggingState(Drag_MouseTab))
        {
            // Moving the tab is always allowed because it does not mean moving the
            // dock widget around
            impl->moveTab(e);
        }

        QPoint ptMapped = mapToParent(e->pos());
        bool bMouseOutsideBar = (ptMapped.x() < 0) || (ptMapped.x() > parentWidget()->rect().right());
        // Maybe a fixed drag distance is better here ?
        r_int32 nDragDistanceY = qAbs(impl->m_globalDragStartMousePosition.y() - globalPositionOf(e).y());
        if (nDragDistanceY >= IDockManager::startDragDistance() || bMouseOutsideBar)
        {
            // If this is the last dock area in a dock container with only
            // one single dock widget it does not make  sense to move it to a new
            // floating widget and leave this one empty
            if (impl->m_pDockArea->dockPanel()->isFloating()
                && impl->m_pDockArea->openDockWidgetsCount() == 1
                && impl->m_pDockArea->dockPanel()->visibleDockAreaCount() == 1)
            {
                return;
            }


            // bFloating is only allowed for widgets that are floatable
            // We can create the drag preview if the widget is movable.
            EDockFeatures fts = impl->m_pDockWidget->features();
            if (fts.testFlag(Feat_Floatable) || (fts.testFlag(Feat_Movable)))
            {
                // If we undock, we need to restore the initial position of this
                // tab because it looks strange if it remains on its dragged position
                if (impl->isDraggingState(Drag_MouseTab))
                {
                    parentWidget()->layout()->update();
                }
                impl->startFloating();
            }
            return;
        }
        else if (impl->m_pDockArea->openDockWidgetsCount() > 1
            && (globalPositionOf(e) - impl->m_globalDragStartMousePosition).manhattanLength() >= QApplication::startDragDistance()) // Wait a few pixels before start moving
        {
            // If we start dragging the tab, we save its initial position to
            // restore it later
            if (Drag_MouseTab != impl->m_eDragState)
            {
                impl->m_tabDragStartPosition = this->pos();
            }
            impl->m_eDragState = Drag_MouseTab;
            return;
        }

        Super::mouseMoveEvent(e);
    }

    void CDockTabPage::contextMenuEvent(QContextMenuEvent* e)
    {
        e->accept();
        if (impl->isDraggingState(Drag_WidgetDragging))
        {
            return;
        }

        impl->saveDragStartMousePosition(e->globalPos());

        const bool bFloatable = impl->m_pDockWidget->features().testFlag(Feat_Floatable);
        const bool bNotOnlyTabInContainer = !impl->m_pDockArea->dockPanel()->hasTopLevelDockWidget();
        const bool bTopLevelArea = impl->m_pDockArea->isTopLevelArea();
        const bool bDetachable = bFloatable && bNotOnlyTabInContainer;
        QAction* pAction;
        QMenu pMenu(this);

        if (!bTopLevelArea)
        {
            pAction = pMenu.addAction(tr("Detach"), this, SLOT(slotDetachDockWidget()));
            pAction->setEnabled(bDetachable);
            if (CDockConfig::testAutoHideFlag(AutoHide_Enabled))
            {
                pAction = pMenu.addAction(tr("Pin"), this, SLOT(slotAutoHideDockWidget()));
                bool bPinnable = impl->m_pDockWidget->features().testFlag(Feat_Pinnable);
                pAction->setEnabled(bPinnable);

                QMenu* menu = pMenu.addMenu(tr("Pin To..."));
                menu->setEnabled(bPinnable);
                impl->createAutoHideToAction(tr("Top"), SB_Top, menu);
                impl->createAutoHideToAction(tr("Left"), SB_Left, menu);
                impl->createAutoHideToAction(tr("Right"), SB_Right, menu);
                impl->createAutoHideToAction(tr("Bottom"), SB_Bottom, menu);
            }
        }

        pMenu.addSeparator();
        pAction = pMenu.addAction(tr("Close"), this, SIGNAL(sigCloseRequested()));
        pAction->setEnabled(isClosable());
        if (impl->m_pDockArea->openDockWidgetsCount() > 1)
        {
            pAction = pMenu.addAction(tr("Close Others"), this, SIGNAL(sigCloseOtherTabsRequested()));
        }
        pMenu.exec(e->globalPos());
    }

    bool CDockTabPage::isActiveTab() const
    {
        return impl->m_bActiveTab;
    }

    void CDockTabPage::setActiveTab(bool bActive)
    {
        impl->updateCloseButtonVisibility(bActive);

        // Focus related stuff
        if (CDockConfig::testAttribute(Attr_FocusHighlight) && !impl->m_pDockWidget->dockManager()->isRestoringState())
        {
            bool bUpdateFocusStyle = false;
            if (bActive && !hasFocus())
            {
                //setFocus(Qt::OtherFocusReason);
                impl->focusController()->setDockWidgetTabFocused(this);
                bUpdateFocusStyle = true;
            }

            if (impl->m_bActiveTab == bActive)
            {
                if (bUpdateFocusStyle)
                {
                    updateStyle();
                }
                return;
            }
        }
        else if (impl->m_bActiveTab == bActive)
        {
            return;
        }

        impl->m_bActiveTab = bActive;
        updateStyle();
        update();
        updateGeometry();

        Q_EMIT sigActiveTabChanged();
    }

    IDockableWidget* CDockTabPage::dockWidget() const
    {
        return impl->m_pDockWidget;
    }

    void CDockTabPage::setDockAreaWidget(CDockArea* pDockArea)
    {
        impl->m_pDockArea = pDockArea;
    }

    CDockArea* CDockTabPage::dockArea() const
    {
        return impl->m_pDockArea;
    }

    void CDockTabPage::setIcon(const QIcon& icon)
    {
        QBoxLayout* m_pLayout = qobject_cast<QBoxLayout*>(layout());
        if (!impl->m_pIconLabel && icon.isNull())
        {
            return;
        }

        if (!impl->m_pIconLabel)
        {
            impl->m_pIconLabel = new QLabel();
            impl->m_pIconLabel->setAlignment(Qt::AlignVCenter);
            impl->m_pIconLabel->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
            tkb::setToolTip(impl->m_pIconLabel, impl->m_pTitleLabel->toolTip());
            m_pLayout->insertWidget(0, impl->m_pIconLabel, Qt::AlignVCenter);
            m_pLayout->insertSpacing(1, qRound(1.5 * m_pLayout->contentsMargins().left() / 2.0));
        }
        else if (icon.isNull())
        {
            // Remove m_icon label and spacer item
            m_pLayout->removeWidget(impl->m_pIconLabel);
            m_pLayout->removeItem(m_pLayout->itemAt(0));
            delete impl->m_pIconLabel;
            impl->m_pIconLabel = nullptr;
        }

        impl->m_icon = icon;
        impl->updateIcon();
    }

    const QIcon& CDockTabPage::icon() const
    {
        return impl->m_icon;
    }

    QString CDockTabPage::text() const
    {
        return impl->m_pTitleLabel->text();
    }


    //============================================================================
    void CDockTabPage::mouseDoubleClickEvent(QMouseEvent* e)
    {
        if (e->button() == Qt::LeftButton)
        {
            // If this is the last dock area in a dock container it does not make
            // sense to move it to a new floating widget and leave this one
            // empty
            if ((!impl->m_pDockArea->dockPanel()->isFloating() || impl->m_pDockArea->dockWidgetsCount() > 1)
                && impl->m_pDockWidget->features().testFlag(Feat_Floatable))
            {
                e->accept();
                impl->saveDragStartMousePosition(globalPositionOf(e));
                impl->startFloating(Drag_Inactive);
            }
        }

        Super::mouseDoubleClickEvent(e);
    }

    void CDockTabPage::setVisible(bool bVisible)
    {
        bVisible &= !impl->m_pDockWidget->features().testFlag(Feat_NoTab);
        Super::setVisible(bVisible);
    }

    void CDockTabPage::setText(const QString& qsTitle)
    {
        impl->m_pTitleLabel->setText(qsTitle);
    }

    bool CDockTabPage::isTitleElided() const
    {
        return impl->m_pTitleLabel->isElided();
    }

    bool CDockTabPage::isClosable() const
    {
        return impl->m_pDockWidget && impl->m_pDockWidget->features().testFlag(Feat_Closable);
    }

    void CDockTabPage::slotDetachDockWidget()
    {
        if (!impl->m_pDockWidget->features().testFlag(Feat_Floatable))
        {
            return;
        }

        impl->saveDragStartMousePosition(QCursor::pos());
        impl->startFloating(Drag_Inactive);
    }

    void CDockTabPage::slotAutoHideDockWidget()
    {
        impl->m_pDockWidget->slotSetAutoHide(true);
    }

    void CDockTabPage::slotAutoHideToActionClicked()
    {
        r_int32 location = sender()->property(LocationProperty).toInt();
        impl->m_pDockWidget->slotToggleAutoHide((ESideBarLocation)location);
    }

    bool CDockTabPage::event(QEvent* e)
    {
#ifndef QT_NO_TOOLTIP
        if (e->type() == QEvent::ToolTipChange)
        {
            const QString qsText = toolTip();
            impl->m_pTitleLabel->setToolTip(qsText);
            if (impl->m_pIconLabel)
            {
                impl->m_pIconLabel->setToolTip(qsText);
            }
        }
#endif
        if (e->type() == QEvent::StyleChange)
        {
            impl->updateIcon();
        }
        return Super::event(e);
    }

    void CDockTabPage::updateDockWidgetFeatures()
    {
        impl->updateCloseButtonSizePolicy();
        impl->updateCloseButtonVisibility(isActiveTab());
    }

    void CDockTabPage::setElideMode(Qt::TextElideMode mode)
    {
        impl->m_pTitleLabel->setElideMode(mode);
    }

    void CDockTabPage::updateStyle()
    {
        repolishStyle(this, Repolish_Direct);
    }

    QSize CDockTabPage::iconSize() const
    {
        return impl->m_iconSize;
    }

    void CDockTabPage::setIconSize(const QSize& size)
    {
        impl->m_iconSize = size;
        impl->updateIcon();
    }

} // namespace tkb
// EOF CDockTabPage.cpp
