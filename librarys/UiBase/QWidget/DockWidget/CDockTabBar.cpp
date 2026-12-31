#include "CDockTabBar.h"

#include "CFloatingDragPreview.h"

#include "CFloatingPanel.h"
#include "CDockArea.h"
#include "CDockOverlay.h"
#include "IDockManager.h"
#include "IDockableWidget.h"
#include "CDockTabPage.h"

#include <iostream>
#include <QtWidgets/qscrollbar.h>


namespace tkb
{
    /************************************************************************/
    /* class CDockTabBarPrivate                                         */
    /************************************************************************/
    class CDockTabBarPrivate
    {
    public:
        CDockTabBarPrivate(CDockTabBar* _this)
            : impl(_this)
            , m_nCurrentIndex(-1)
            , m_pTabsWidget(nullptr)
            , m_pTabsLayout(nullptr)
            //, m_pDockArea(nullptr)
        {

        }

        CDockTabPage* firstTab() const { return impl->tab(0); }
        CDockTabPage* lastTab() const { return impl->tab(impl->count() - 1); }

        void updateTabs()
        {
            // Set active TAB and update all other tabs to be inactive
            for (r_int32 i = 0; i < impl->count(); ++i)
            {
                CDockTabPage* pTabWidget = impl->tab(i);
                if (!pTabWidget)
                {
                    continue;
                }

                if (i == m_nCurrentIndex)
                {
                    pTabWidget->show();
                    pTabWidget->setActiveTab(true);
                    // Sometimes the synchronous calculation of the rectangular area fails
                    // Therefore we use QTimer::singleShot here to execute the call
                    // within the event loop - see #520
                    QTimer::singleShot(0, [&, pTabWidget] {
                        impl->ensureWidgetVisible(pTabWidget);
                        });
                }
                else
                {
                    pTabWidget->setActiveTab(false);
                }
            }
        }

        CDockTabBar*                                impl;
        r_int32                                             m_nCurrentIndex;
        QWidget*                                        m_pTabsWidget;
        QBoxLayout*                                     m_pTabsLayout;
        //CDockArea*                                 m_pDockArea;
    }; // class CDockTabBarPrivate


    /************************************************************************/
    /* class CDockTabBar                                                */
    /************************************************************************/
    CDockTabBar::CDockTabBar(QWidget* parent)
        : Super(parent)
    {
        impl = boost::make_shared<CDockTabBarPrivate>(this);
        //impl->m_pDockArea = parent;
        setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        setFrameStyle(QFrame::NoFrame);
        setWidgetResizable(true);
        setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

        impl->m_pTabsWidget = new QWidget();
        impl->m_pTabsWidget->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        impl->m_pTabsWidget->setObjectName("tabsContainerWidget");
        impl->m_pTabsLayout = new QBoxLayout(QBoxLayout::LeftToRight);
        impl->m_pTabsLayout->setContentsMargins(0, 0, 0, 0);
        impl->m_pTabsLayout->setSpacing(0);
        impl->m_pTabsLayout->addStretch(1);
        impl->m_pTabsWidget->setLayout(impl->m_pTabsLayout);
        setWidget(impl->m_pTabsWidget);

        setFocusPolicy(Qt::NoFocus);
    }

    CDockTabBar::~CDockTabBar()
    {

    }

    void CDockTabBar::wheelEvent(QWheelEvent* e)
    {
        e->accept();
        const r_int32 nDirection = e->angleDelta().y();
        if (nDirection < 0)
        {
            horizontalScrollBar()->setValue(horizontalScrollBar()->value() + 20);
        }
        else
        {
            horizontalScrollBar()->setValue(horizontalScrollBar()->value() - 20);
        }
    }

    void CDockTabBar::slotSetCurrentIndex(r_int32 nIndex)
    {
        if (nIndex == impl->m_nCurrentIndex)
        {
            return;
        }

        if (nIndex < -1 || nIndex >(count() - 1))
        {
            qWarning() << Q_FUNC_INFO << "Invalid index" << nIndex;
            return;
        }

        Q_EMIT sigCurrentChanging(nIndex);
        impl->m_nCurrentIndex = nIndex;
        impl->updateTabs();
        updateGeometry();
        Q_EMIT sigCurrentChanged(nIndex);
    }

    r_int32 CDockTabBar::count() const
    {
        // The tab bar contains a stretch item as last item
        return impl->m_pTabsLayout->count() - 1;
    }

    void CDockTabBar::insertTab(r_int32 nIndex, CDockTabPage* pTab)
    {
        impl->m_pTabsLayout->insertWidget(nIndex, pTab);
        connect(pTab, SIGNAL(sigClicked()), this, SLOT(slotTabClicked()));
        connect(pTab, SIGNAL(sigCloseRequested()), this, SLOT(slotTabCloseRequested()));
        connect(pTab, SIGNAL(sigCloseOtherTabsRequested()), this, SLOT(slotCloseOtherTabsRequested()));
        connect(pTab, SIGNAL(sigMoved(QPoint)), this, SLOT(slotTabWidgetMoved(QPoint)));
        connect(pTab, SIGNAL(sigElidedChanged(bool)), this, SIGNAL(sigElidedChanged(bool)));
        pTab->installEventFilter(this);
        Q_EMIT sigTabInserted(nIndex);
        if (nIndex <= impl->m_nCurrentIndex)
        {
            slotSetCurrentIndex(impl->m_nCurrentIndex + 1);
        }
        else if (impl->m_nCurrentIndex == -1)
        {
            slotSetCurrentIndex(nIndex);
        }

        updateGeometry();
    }

    void CDockTabBar::removeTab(CDockTabPage* pTab)
    {
        if (!count())
        {
            return;
        }

        r_int32 nNewCurrentIndex = currentIndex();
        r_int32 nRemoveIndex = impl->m_pTabsLayout->indexOf(pTab);
        if (count() == 1)
        {
            nNewCurrentIndex = -1;
        }
        if (nNewCurrentIndex > nRemoveIndex)
        {
            nNewCurrentIndex--;
        }
        else if (nNewCurrentIndex == nRemoveIndex)
        {
            nNewCurrentIndex = -1;
            // First we watk to the right to search for the next bVisible tab
            for (r_int32 i = (nRemoveIndex + 1); i < count(); ++i)
            {
                if (tab(i)->isVisibleTo(this))
                {
                    nNewCurrentIndex = i - 1;
                    break;
                }
            }

            // If there is no bVisible tab right to this tab then we watk to
            // the left to find a bVisible tab
            if (nNewCurrentIndex < 0)
            {
                for (r_int32 i = (nRemoveIndex - 1); i >= 0; --i)
                {
                    if (tab(i)->isVisibleTo(this))
                    {
                        nNewCurrentIndex = i;
                        break;
                    }
                }
            }
        }

        Q_EMIT sigRemovingTab(nRemoveIndex);
        impl->m_pTabsLayout->removeWidget(pTab);
        pTab->disconnect(this);
        pTab->removeEventFilter(this);

        if (nNewCurrentIndex != impl->m_nCurrentIndex)
        {
            slotSetCurrentIndex(nNewCurrentIndex);
        }
        else
        {
            impl->updateTabs();
        }

        updateGeometry();
    }

    r_int32 CDockTabBar::currentIndex() const
    {
        return impl->m_nCurrentIndex;
    }

    CDockTabPage* CDockTabBar::currentTab() const
    {
        if (impl->m_nCurrentIndex < 0 
            || impl->m_nCurrentIndex >= impl->m_pTabsLayout->count())
        {
            return nullptr;
        }
        else
        {
            return qobject_cast<CDockTabPage*>(impl->m_pTabsLayout->itemAt(impl->m_nCurrentIndex)->widget());
        }
    }


    void CDockTabBar::slotTabClicked()
    {
        CDockTabPage* pTab = qobject_cast<CDockTabPage*>(sender());
        if (!pTab)
        {
            return;
        }

        r_int32 nIndex = impl->m_pTabsLayout->indexOf(pTab);
        if (nIndex < 0)
        {
            return;
        }
        slotSetCurrentIndex(nIndex);
        Q_EMIT sigTabBarClicked(nIndex);
    }

    void CDockTabBar::slotTabCloseRequested()
    {
        CDockTabPage* pTab = qobject_cast<CDockTabPage*>(sender());
        r_int32 nIndex = impl->m_pTabsLayout->indexOf(pTab);
        slotCloseTab(nIndex);
    }

    void CDockTabBar::slotCloseOtherTabsRequested()
    {
        CDockTabPage* pSender = qobject_cast<CDockTabPage*>(sender());
        for (r_int32 i = 0; i < count(); ++i)
        {
            CDockTabPage* pTab = tab(i);
            if (pTab->isClosable() && !pTab->isHidden() && pTab != pSender)
            {
                // If the dock widget is deleted with the slotCloseTab() call, its tab
                // it will no longer be in the layout, and thus the index needs to
                // be updated to not skip any tabs
                r_int32 nOffset = pTab->dockWidget()->features().testFlag(
                    Feat_DeleteOnClose) ? 1 : 0;
                slotCloseTab(i);

                // If the the dock widget blocks closing, i.e. if the flag
                // CustomCloseHandling is set, and the dock widget is still open,
                // then we do not need to correct the index
                if (pTab->dockWidget()->isClosed())
                {
                    i -= nOffset;
                }
            }
        }
    }

    CDockTabPage* CDockTabBar::tab(r_int32 nIndex) const
    {
        if (nIndex >= count() || nIndex < 0)
        {
            return nullptr;
        }
        return qobject_cast<CDockTabPage*>(impl->m_pTabsLayout->itemAt(nIndex)->widget());
    }

    void CDockTabBar::addTab(CDockTabPage* pTab)
    {
        r_int32 nIndex = count();
        insertTab(nIndex, pTab);
    }

    void CDockTabBar::slotTabWidgetMoved(const QPoint& ptGlobal)
    {
        CDockTabPage* pMovingTab = qobject_cast<CDockTabPage*>(sender());
        if (!pMovingTab)
        {
            return;
        }

        r_int32 nFromIndex = impl->m_pTabsLayout->indexOf(pMovingTab);
        QPoint ptMouse = mapFromGlobal(ptGlobal);
        ptMouse.rx() = qMax(impl->firstTab()->geometry().left(), ptMouse.x());
        ptMouse.rx() = qMin(impl->lastTab()->geometry().right(), ptMouse.x());
        r_int32 nToIndex = -1;
        // Find tab under mouse
        for (r_int32 i = 0; i < count(); ++i)
        {
            CDockTabPage* pDropTab = tab(i);
            if (pDropTab == pMovingTab || !pDropTab->isVisibleTo(this)
                || !pDropTab->geometry().contains(ptMouse))
            {
                continue;
            }

            nToIndex = impl->m_pTabsLayout->indexOf(pDropTab);
            if (nToIndex == nFromIndex)
            {
                nToIndex = -1;
            }
            break;
        }

        if (nToIndex > -1)
        {
            impl->m_pTabsLayout->removeWidget(pMovingTab);
            impl->m_pTabsLayout->insertWidget(nToIndex, pMovingTab);
            TK_PRINT("sigTabMoved from " << nFromIndex << " to " << nToIndex);
            Q_EMIT sigTabMoved(nFromIndex, nToIndex);
            slotSetCurrentIndex(nToIndex);
        }
        else
        {
            // Ensure that the sigMoved tab is reset to its start position
            impl->m_pTabsLayout->update();
        }
    }

    void CDockTabBar::slotCloseTab(r_int32 nIndex)
    {
        if (nIndex < 0 || nIndex >= count())
        {
            return;
        }

        CDockTabPage* pTab = tab(nIndex);
        if (pTab->isHidden())
        {
            return;
        }
        Q_EMIT sigTabCloseRequested(nIndex);
    }

    bool CDockTabBar::eventFilter(QObject* watched, QEvent* e)
    {
        bool bResult = Super::eventFilter(watched, e);
        CDockTabPage* pTab = qobject_cast<CDockTabPage*>(watched);
        if (!pTab)
        {
            return bResult;
        }

        switch (e->type())
        {
        case QEvent::Hide:
            Q_EMIT sigTabClosed(impl->m_pTabsLayout->indexOf(pTab));
            updateGeometry();
            break;

        case QEvent::Show:
            Q_EMIT sigTabOpened(impl->m_pTabsLayout->indexOf(pTab));
            updateGeometry();
            break;

            // Setting the qsText of a tab will cause a LayoutRequest event
        case QEvent::LayoutRequest:
            updateGeometry();
            break;

        default:
            break;
        }

        return bResult;
    }

    bool CDockTabBar::isTabOpen(r_int32 nIndex) const
    {
        if (nIndex < 0 || nIndex >= count())
        {
            return false;
        }

        return !tab(nIndex)->isHidden();
    }

    QSize CDockTabBar::minimumSizeHint() const
    {
        QSize nSize = sizeHint();
        nSize.setWidth(10);
        return nSize;
    }

    QSize CDockTabBar::sizeHint() const
    {
        return impl->m_pTabsWidget->sizeHint();
    }

    r_int32 CDockTabBar::tabAt(const QPoint& pt) const
    {
        if (!isVisible())
        {
            return Tab_Invalid;
        }

        if (pt.x() < tab(0)->geometry().x())
        {
            return -1;
        }

        for (r_int32 i = 0; i < count(); ++i)
        {
            if (tab(i)->geometry().contains(pt))
            {
                return i;
            }
        }

        return count();
    }

    r_int32 CDockTabBar::tabInsertIndexAt(const QPoint& pt) const
    {
        r_int32 nIndex = tabAt(pt);
        if (nIndex == Tab_Invalid)
        {
            return Tab_DefaultInsert;
        }
        else
        {
            return (nIndex < 0) ? 0 : nIndex;
        }
    }

} // namespace tkb
// EOF CDockTabBar.cpp