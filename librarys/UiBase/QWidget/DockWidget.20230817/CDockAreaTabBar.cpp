#include "CDockAreaTabBar.h"
#include "CDockTabControl.h"
#include "CDockFrame.h"

namespace LKB
{
    /************************************************************************/
    /* class CDockAreaTabBar                                                */
    /************************************************************************/
    CDockAreaTabBar::CDockAreaTabBar(CDockFrame* parent /*= NULL*/)
        : QScrollArea(parent)
        , m_pDockFrame(parent)
        , m_pTabsLayout(NULL)
        , m_pTabsContainer(NULL)
        , m_nCurrentIndex(-1)
    {
        setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        setFrameStyle(QFrame::NoFrame);
        setWidgetResizable(true);
        setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

        m_pTabsContainer = new QWidget();
        m_pTabsContainer->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        m_pTabsContainer->setObjectName("tabsContainerWidget");
        m_pTabsLayout = new QBoxLayout(QBoxLayout::LeftToRight);
        m_pTabsLayout->setContentsMargins(0, 0, 0, 0);
        m_pTabsLayout->setSpacing(0);
        m_pTabsLayout->addStretch(1);
        m_pTabsContainer->setLayout(m_pTabsLayout);
        setWidget(m_pTabsContainer);

        setFocusPolicy(Qt::NoFocus);
    }

    CDockAreaTabBar::~CDockAreaTabBar()
    {

    }

    int CDockAreaTabBar::count() const
    {
        if (NULL != m_pTabsLayout)
        {
            return m_pTabsLayout->count() - 1;
        }
        return -1;
    }

    int CDockAreaTabBar::currentIndex() const
    {
        return m_nCurrentIndex;
    }

    bool CDockAreaTabBar::isTabOpen(int nIndex) const
    {
        if (nIndex < 0
            || nIndex >= count()
            || NULL == tab(nIndex))
        {
            return false;
        }
        return !tab(nIndex)->isHidden();
    }

    void CDockAreaTabBar::setCurrentIndex(int nIndex)
    {
        if (nIndex == m_nCurrentIndex)
        {
            return;
        }

        if (nIndex < -1 || nIndex >(count() - 1))
        {
            return;
        }

        emit sigCurrentChanging(nIndex);
        m_nCurrentIndex = nIndex;
        updateTabs();
        updateGeometry();
        emit sigCurrentChanged(nIndex);
    }

    void CDockAreaTabBar::closeTab(int nIndex)
    {
        slotCloseTab(nIndex);
    }

    void CDockAreaTabBar::removeTab(CDockTabControl* pTab)
    {
        if (count() < 0 || NULL == pTab)
        {
            return;
        }

        int nNewCurrentIndex = currentIndex();
        int nRemoveIndex = m_pTabsLayout->indexOf(pTab);
        if (1 == count())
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
            for (int nIndex = (nRemoveIndex + 1); nIndex < count(); ++nIndex)
            {
                if (NULL != tab(nIndex) && tab(nIndex)->isVisibleTo(this))
                {
                    nNewCurrentIndex = nIndex - 1;
                    break;
                }
            }

            if (nNewCurrentIndex < 0)
            {
                for (int nIndex = (nRemoveIndex - 1); nIndex >= 0; --nIndex)
                {
                    if (NULL != tab(nIndex) && tab(nIndex)->isVisibleTo(this))
                    {
                        nNewCurrentIndex = nIndex;
                        break;
                    }
                }
            }
        }

        emit sigRemovingTab(nRemoveIndex);
        m_pTabsLayout->removeWidget(pTab);
        pTab->disconnect(this);
        pTab->removeEventFilter(this);

        if (nNewCurrentIndex != m_nCurrentIndex)
        {
            slotCurrentIndexChange(nNewCurrentIndex);
        }
        else
        {
            updateTabs();
        }
        updateGeometry();
    }

    void CDockAreaTabBar::insertTab(int nIndex, CDockTabControl* pTab)
    {
        if (NULL != pTab)
        {
            m_pTabsLayout->insertWidget(nIndex, pTab);
            connect(pTab, SIGNAL(sigClicked()), this, SLOT(slotTabClicked()));
            connect(pTab, SIGNAL(sigCloseRequested()), this, SLOT(slotTabCloseRequested()));
            connect(pTab, SIGNAL(sigCloseOtherTabsRequested()), this, SLOT(slotCloseOtherTabsRequested()));
            connect(pTab, SIGNAL(sigMoved(const QPoint&)), this, SLOT(slotTabWidgetMoved(const QPoint&)));
            connect(pTab, SIGNAL(sigElidedChanged(bool)), this, SIGNAL(sigElidedChanged(bool)));
        
            pTab->installEventFilter(this);
            emit sigTabInserted(nIndex);
        }

        if (nIndex <= m_nCurrentIndex)
        {
            slotCurrentIndexChange(m_nCurrentIndex + 1);
        }
        else if (-1 == m_nCurrentIndex)
        {
            slotCurrentIndexChange(m_nCurrentIndex);
        }
        updateGeometry();
    }

    CDockTabControl* CDockAreaTabBar::tab(int nIndex) const
    {
        if (nIndex >= count()
            || nIndex < 0
            || NULL == m_pTabsLayout->itemAt(nIndex))
        {
            return NULL;
        }
        return dynamic_cast<CDockTabControl*>(m_pTabsLayout->itemAt(nIndex)->widget());
    }

    CDockTabControl* CDockAreaTabBar::currentTab() const
    {
        if (m_nCurrentIndex >= 0)
        {
            if (NULL != m_pTabsLayout->itemAt(m_nCurrentIndex))
            {
                return dynamic_cast<CDockTabControl*>(m_pTabsLayout->itemAt(m_nCurrentIndex)->widget());
            }
        }
        return NULL;
    }

    void CDockAreaTabBar::slotTabClicked()
    {
        CDockTabControl* pTab = dynamic_cast<CDockTabControl*>(sender());
        if (NULL == pTab)
        {
            return;
        }

        int nIndex = m_pTabsLayout->indexOf(pTab);
        if (nIndex < 0)
        {
            return;
        }

        slotCurrentIndexChange(nIndex);
        emit sigTabBarClicked(nIndex);
    }

    void CDockAreaTabBar::slotTabCloseRequested()
    {
        CDockTabControl* pTab = dynamic_cast<CDockTabControl*>(sender());
        if (NULL != pTab)
        {
            int nIndex = m_pTabsLayout->indexOf(pTab);
            slotCloseTab(nIndex);
        }
    }

    void CDockAreaTabBar::slotCloseOtherTabsRequested()
    {
        CDockTabControl* pTab = dynamic_cast<CDockTabControl*>(sender());
        for (int nIndex = 0; nIndex < count(); ++nIndex)
        {
            CDockTabControl* pTmp = tab(nIndex);
            if (NULL != pTmp
                //&& NULL != pTmp->dockFrame()
                //&& pTmp->isClosable()
                //&& !pTmp->isHidden()
                && pTmp != pTab)
            {
                //int Offset = pTab->dockFrame()->features().testFlag(EFEATURE_DELETEONCLOSE) ? 1 : 0;
                slotCloseTab(nIndex);
               // if (pTmp->dockFrame()->isClosed())
                {
                    //nIndex -= Offset;
                }
            }
        }
    }

    void CDockAreaTabBar::slotCloseTab(int nIndex)
    {
        if (nIndex < 0 || nIndex >= count())
        {
            return;
        }

        CDockTabControl* pTab = tab(nIndex);
        if (NULL == pTab || pTab->isHidden())
        {
            return;
        }
        emit sigTabCloseRequested(nIndex);
    }

    void CDockAreaTabBar::slotCurrentIndexChange(int nIndex)
    {
        if (nIndex == m_nCurrentIndex)
        {
            return;
        }

        if (nIndex < -1 || nIndex >(count() - 1))
        {
            return;
        }

        emit sigCurrentChanging(nIndex);
        m_nCurrentIndex = nIndex;
        updateTabs();
        updateGeometry();
        emit sigCurrentChanged(nIndex);
    }

    void CDockAreaTabBar::slotTabWidgetMoved(const QPoint& pt)
    {
        CDockTabControl* pMovingTab = dynamic_cast<CDockTabControl*>(sender());
        if (NULL == pMovingTab)
        {
            return;
        }

        int nFromIndex = m_pTabsLayout->indexOf(pMovingTab);
        QPoint mPt = mapFromGlobal(pt);
        if (NULL != firstTab())
        {
            mPt.rx() = qMax(firstTab()->geometry().left(), mPt.x());
        }

        if (NULL != lastTab())
        {
            mPt.rx() = qMin(lastTab()->geometry().right(), mPt.x());
        }

        int nToIndex = -1;
        for (int nIndex = 0; nIndex < count(); ++nIndex)
        {
            CDockTabControl* pDropTab = tab(nIndex);
            if (NULL == pDropTab
                || pDropTab == pMovingTab
                || !pDropTab->isVisibleTo(this)
                || !pDropTab->geometry().contains(mPt))
            {
                continue;
            }

            nToIndex = m_pTabsLayout->indexOf(pDropTab);
            if (nToIndex == nFromIndex)
            {
                nToIndex = -1;
            }
            break;
        }

        if (nToIndex > -1)
        {
            m_pTabsLayout->removeWidget(pMovingTab);
            m_pTabsLayout->insertWidget(nToIndex, pMovingTab);

            emit sigTabMoved(nFromIndex, nToIndex);
            slotCurrentIndexChange(nToIndex);
        }
        else
        {
            m_pTabsLayout->update();
        }
    }

    QSize CDockAreaTabBar::minimumSizeHint() const
    {
        QSize sz = sizeHint();
        sz.setWidth(10);
        return sz;
    }

    void CDockAreaTabBar::wheelEvent(QWheelEvent* e)
    {
        if (NULL != e)
        {
            e->accept();
            const int nDirection = e->angleDelta().y();
            if (nDirection < 0)
            {
                if (NULL != horizontalScrollBar())
                {
                    horizontalScrollBar()->setValue(horizontalScrollBar()->value() + 20);
                }
            }
            else
            {
                if (NULL != horizontalScrollBar())
                {
                    horizontalScrollBar()->setValue(horizontalScrollBar()->value() - 20);
                }
            }
        }
    }

    bool CDockAreaTabBar::eventFilter(QObject* pWatched, QEvent* e)
    {
        bool bResult = QScrollArea::eventFilter(pWatched, e);
        CDockTabControl* pTab = dynamic_cast<CDockTabControl*>(pWatched);
        if (NULL == pTab || NULL == e)
        {
            return bResult;
        }

        switch (e->type())
        {
        case QEvent::Hide:
            emit sigTabClosed(m_pTabsLayout->indexOf(pTab));
            updateGeometry();
            break;

        case QEvent::Show:
            emit sigTabOpened(m_pTabsLayout->indexOf(pTab));
            updateGeometry();
            break;

        case QEvent::LayoutRequest:
            updateGeometry();
            break;

        default:
            break;
        }
        return bResult;
    }

    CDockTabControl* CDockAreaTabBar::firstTab() const
    {
        return tab(0);
    }

    CDockTabControl* CDockAreaTabBar::lastTab() const
    {
        return tab(count() - 1);
    }

    void CDockAreaTabBar::updateTabs()
    {
        for (int nIndex = 0; nIndex < count(); ++nIndex)
        {
            CDockTabControl* pTab = tab(nIndex);
            if (NULL == pTab)
            {
                continue;
            }

            if (nIndex == m_nCurrentIndex)
            {
                pTab->show();
                //pTab->setActiveTab(true);
                ensureWidgetVisible(pTab);
            }
            else
            {
                //pTab->setActiveTab(false);
            }
        }
    }

    QSize CDockAreaTabBar::sizeHint() const
    {
        if (NULL != m_pTabsContainer)
        {
            m_pTabsContainer->sizeHint();
        }
        return QSize();
    }

}