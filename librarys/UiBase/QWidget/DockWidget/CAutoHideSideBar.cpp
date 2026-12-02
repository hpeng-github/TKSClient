#include "CAutoHideSideBar.h"

#include "IDockPanel.h"
#include "CDockTabPage.h"
#include "CDockFocusController.h"
#include "CAutoHidePanel.h"
#include "CDockArea.h"
#include "CDockingStateReader.h"
#include "CAutoHideTab.h"

namespace tkb
{
    class CTabsWidget;

    /************************************************************************/
    /* class CAutoHideSideBarPrivate                                        */
    /************************************************************************/
    class CAutoHideSideBarPrivate
    {
    public:
        CAutoHideSideBarPrivate(CAutoHideSideBar* _this)
            : impl(_this)
            , m_pDockPanel(nullptr)
            , m_pTabsWidget(nullptr)
            , m_pTabsLayout(nullptr)
            , m_orientation(Qt::Horizontal)
            , m_eSideTabArea(ESideBarLocation::SB_Left)
        {

        }

        bool isHorizontal() const { return Qt::Horizontal == m_orientation; }

        void handleViewportEvent(QEvent* e)
        {
            switch (e->type())
            {
            case QEvent::ChildRemoved:
                if (m_pTabsLayout->isEmpty())
                {
                    impl->hide();
                }
                break;

            default:
                break;
            }
        }

        CAutoHideSideBar*                              impl;
        IDockPanel*                                    m_pDockPanel;
        CTabsWidget*                                   m_pTabsWidget;
        QBoxLayout*                                    m_pTabsLayout;
        Qt::Orientation                                m_orientation;
        ESideBarLocation                               m_eSideTabArea;

    }; // class CAutoHideSideBarPrivate


    /************************************************************************/
    /* class CTabsWidget                                                    */
    /************************************************************************/
    class CTabsWidget : public QWidget
    {
    public:
        using QWidget::QWidget;
        using Super = QWidget;

        CAutoHideSideBarPrivatePtr m_pEventHandler;

        virtual QSize minimumSizeHint() const override { return Super::sizeHint(); }

        virtual bool event(QEvent* e) override
        {
            m_pEventHandler->handleViewportEvent(e);
            return Super::event(e);
        }
    };

    
    /************************************************************************/
    /* class CAutoHideSideBar                                               */
    /************************************************************************/
    CAutoHideSideBar::CAutoHideSideBar(IDockPanel* parent, ESideBarLocation area)
        : Super(parent)
    {
        impl = boost::make_shared<CAutoHideSideBarPrivate>(this);
        impl->m_eSideTabArea = area;
        impl->m_pDockPanel = parent;
        impl->m_orientation = (area == ESideBarLocation::SB_Bottom || area == ESideBarLocation::SB_Top)
            ? Qt::Horizontal : Qt::Vertical;

        setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        setFrameStyle(QFrame::NoFrame);
        setWidgetResizable(true);
        setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

        impl->m_pTabsWidget = new CTabsWidget();
        impl->m_pTabsWidget->m_pEventHandler = impl;
        impl->m_pTabsWidget->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        impl->m_pTabsWidget->setObjectName("sideTabsContainerWidget");

        impl->m_pTabsLayout = new QBoxLayout(impl->m_orientation == Qt::Vertical ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
        impl->m_pTabsLayout->setContentsMargins(0, 0, 0, 0);
        impl->m_pTabsLayout->setSpacing(12);
        impl->m_pTabsLayout->addStretch(1);
        impl->m_pTabsWidget->setLayout(impl->m_pTabsLayout);
        setWidget(impl->m_pTabsWidget);

        setFocusPolicy(Qt::NoFocus);
        if (impl->isHorizontal())
        {
            setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        }
        else
        {
            setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
        }

        hide();
    }

    CAutoHideSideBar::~CAutoHideSideBar()
    {
        QList<CAutoHideTab*> tabs = findChildren<CAutoHideTab*>(QString(), Qt::FindDirectChildrenOnly);
        for (CAutoHideTab* pTab : tabs)
        {
            pTab->setParent(nullptr);
        }
    }

    void CAutoHideSideBar::insertTab(r_int32 nIndex, CAutoHideTab* pSideTab)
    {
        pSideTab->setSideBar(this);
        pSideTab->installEventFilter(this);
        // Default insertion is append
        if (nIndex < 0)
        {
            impl->m_pTabsLayout->insertWidget(impl->m_pTabsLayout->count() - 1, pSideTab);
        }
        else
        {
            impl->m_pTabsLayout->insertWidget(nIndex, pSideTab);
        }
        show();
    }

    CAutoHidePanel* CAutoHideSideBar::insertDockWidget(r_int32 nIndex, IDockableWidget* pDockWidget)
    {
        CAutoHidePanel* pAutoHidePanel = new CAutoHidePanel(pDockWidget, impl->m_eSideTabArea, impl->m_pDockPanel);
        pDockWidget->dockManager()->dockFocusController()->clearDockWidgetFocus(pDockWidget);
        CAutoHideTab* pTab = pAutoHidePanel->autoHideTab();
        pDockWidget->setSideTabWidget(pTab);
        insertTab(nIndex, pTab);
        return pAutoHidePanel;
    }

    void CAutoHideSideBar::removeAutoHideWidget(CAutoHidePanel* pAutoHidePanel)
    {
        pAutoHidePanel->autoHideTab()->removeFromSideBar();
        IDockPanel* pPanel = pAutoHidePanel->dockPanel();
        if (pPanel)
        {
            pPanel->removeAutoHideWidget(pAutoHidePanel);
        }
        pAutoHidePanel->setParent(nullptr);
    }

    void CAutoHideSideBar::addAutoHideWidget(CAutoHidePanel* pAutoHidePanel, r_int32 nIndex)
    {
        CAutoHideSideBar* pSideBar = pAutoHidePanel->autoHideTab()->sideBar();
        if (pSideBar == this)
        {
            // If we move to the same tab index or if we insert before the next
            // tab index, then we will end at the same tab position and can leave
            if (pAutoHidePanel->tabIndex() == nIndex
                || (pAutoHidePanel->tabIndex() + 1) == nIndex)
            {
                return;
            }

            // We remove this auto hide widget from the sidebar in the code below
            // and therefore need to correct the nIndex here
            if (pAutoHidePanel->tabIndex() < nIndex)
            {
                --nIndex;
            }
        }

        if (pSideBar)
        {
            pSideBar->removeAutoHideWidget(pAutoHidePanel);
        }
        pAutoHidePanel->setParent(impl->m_pDockPanel);
        pAutoHidePanel->setSideBarLocation(impl->m_eSideTabArea);
        impl->m_pDockPanel->registerAutoHideWidget(pAutoHidePanel);
        insertTab(nIndex, pAutoHidePanel->autoHideTab());
    }


    void CAutoHideSideBar::removeTab(CAutoHideTab* pSideTab)
    {
        pSideTab->removeEventFilter(this);
        impl->m_pTabsLayout->removeWidget(pSideTab);
        if (impl->m_pTabsLayout->isEmpty())
        {
            hide();
        }
    }

    bool CAutoHideSideBar::eventFilter(QObject* watched, QEvent* e)
    {
        CAutoHideTab* pTab = qobject_cast<CAutoHideTab*>(watched);
        if (!pTab)
        {
            return false;
        }

        switch (e->type())
        {
        case QEvent::ShowToParent:
            show();
            break;

        case QEvent::HideToParent:
            {
                if (!hasVisibleTabs())
                {
                    hide();
                }
            }
            break;

        default:
            break;
        }

        return false;
    }

    Qt::Orientation CAutoHideSideBar::orientation() const
    {
        return impl->m_orientation;
    }

    CAutoHideTab* CAutoHideSideBar::tab(r_int32 nIndex) const
    {
        return qobject_cast<CAutoHideTab*>(impl->m_pTabsLayout->itemAt(nIndex)->widget());
    }

    r_int32 CAutoHideSideBar::count() const
    {
        return impl->m_pTabsLayout->count() - 1;
    }

    r_int32 CAutoHideSideBar::visibleTabCount() const
    {
        r_int32 nVisibleTabCount = 0;
        QWidget* pParentWidget = parentWidget();
        for (r_int32 i = 0; i < count(); i++)
        {
            if (tab(i)->isVisibleTo(pParentWidget))
            {
                nVisibleTabCount++;
            }
        }

        return nVisibleTabCount;
    }

    bool CAutoHideSideBar::hasVisibleTabs() const
    {
        QWidget* pParentWidget = parentWidget();
        for (r_int32 i = 0; i < count(); i++)
        {
            if (tab(i)->isVisibleTo(pParentWidget))
            {
                return true;
            }
        }

        return false;
    }

    r_int32 CAutoHideSideBar::indexOfTab(const CAutoHideTab& tab) const
    {
        for (r_int32 i = 0; i < count(); i++)
        {
            if (this->tab(i) == &tab)
            {
                return i;
            }
        }

        return -1;
    }

    ESideBarLocation CAutoHideSideBar::sideBarLocation() const
    {
        return impl->m_eSideTabArea;
    }

    void CAutoHideSideBar::saveState(QXmlStreamWriter& s) const
    {
        if (!count())
        {
            return;
        }

        s.writeStartElement("SideBar");
        s.writeAttribute("Area", QString::number(sideBarLocation()));
        s.writeAttribute("Tabs", QString::number(count()));

        for (r_int32 i = 0; i < count(); ++i)
        {
            CAutoHideTab* pTab = tab(i);
            if (!pTab)
            {
                continue;
            }

            pTab->dockWidget()->autoHidePanel()->saveState(s);
        }

        s.writeEndElement();
    }

    QSize CAutoHideSideBar::minimumSizeHint() const
    {
        QSize size = sizeHint();
        size.setWidth(10);
        return size;
    }

    QSize CAutoHideSideBar::sizeHint() const
    {
        return impl->m_pTabsWidget->sizeHint();
    }

    r_int32 CAutoHideSideBar::spacing() const
    {
        return impl->m_pTabsLayout->spacing();
    }

    void CAutoHideSideBar::setSpacing(r_int32 nSpacing)
    {
        impl->m_pTabsLayout->setSpacing(nSpacing);
    }

    IDockPanel* CAutoHideSideBar::dockPanel() const
    {
        return impl->m_pDockPanel;
    }

    r_int32 CAutoHideSideBar::tabAt(const QPoint& pt) const
    {
        if (!isVisible())
        {
            return Tab_Invalid;
        }

        if (orientation() == Qt::Horizontal)
        {
            if (pt.x() < tab(0)->geometry().x())
            {
                return -1;
            }
        }
        else
        {
            if (pt.y() < tab(0)->geometry().y())
            {
                return -1;
            }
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

    r_int32 CAutoHideSideBar::tabInsertIndexAt(const QPoint& pt) const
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

