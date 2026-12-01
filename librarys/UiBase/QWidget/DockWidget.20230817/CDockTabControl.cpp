#include "CDockTabControl.h"
#include "CDockContainer.h"
#include "CDockTabPage.h"
#include "CDockManager.h"
#include "IDockableWidget.h"

namespace LKB
{
    /************************************************************************/
    /* class CDockTabControl                                                */
    /************************************************************************/
    CDockTabControl::CDockTabControl(QWidget* parent /*= NULL*/)
        : CFrame(parent)
        , m_pLayout(NULL)
        , m_bActivate(false)
        , m_nCurrentTab(-1)
    {
        setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        setFrameStyle(QFrame::NoFrame);
        setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        setFocusPolicy(Qt::NoFocus);
        setObjectName("dock_tab_control");
        createUi();
    }

    CDockTabControl::~CDockTabControl()
    {

    }

    bool CDockTabControl::handleEvent(int nEventID, int nSenderID, int nIntParam, QString qsParam, void* pParam)
    {
        switch (nEventID)
        {
        default:
            break;
        }
        return CFrame::handleEvent(nEventID, nSenderID, nIntParam, qsParam, pParam);
    }

    void CDockTabControl::createUi()
    {
        CWidget* pMainWidget = new CWidget("dock_tab_control", this);
        m_pLayout = new QBoxLayout(QBoxLayout::LeftToRight, pMainWidget);
        m_pLayout->setContentsMargins(0, 0, 0, 0);
        m_pLayout->setSpacing(0);
        m_pLayout->addStretch(1);
        pMainWidget->setLayout(m_pLayout);
        setInnerStretchWidget(pMainWidget);
    }

    void CDockTabControl::updateTabs()
    {
        // Set active TAB and update all other tabs to be inactive
        for (int nIndex = 0; nIndex < count(); ++nIndex)
        {
            CDockTabPage* pPage = tabPage(nIndex);
            if (!pPage)
            {
                continue;
            }

            pPage->setIndex(nIndex);
            if (nIndex == m_nCurrentTab)
            {
                pPage->show();
                pPage->setActive(true);
            }
            else
            {
                pPage->setActive(false);
            }
        }
    }

    void CDockTabControl::insertTabPage(int nIndex, CDockTabPage* pPage)
    {
        if (!m_pLayout)
        {
            return;
        }

        m_pLayout->insertWidget(nIndex, pPage);

        pPage->installEventFilter(this);
        pPage->setIndex(nIndex);
        pPage->setTabControlActive(m_bActivate);
        if (nIndex <= m_nCurrentTab)
        {
            setCurrentIndex(m_nCurrentTab + 1);
        }
        else if (-1 == m_nCurrentTab)
        {
            setCurrentIndex(nIndex);
        }
        updateGeometry();
    }

    void CDockTabControl::removeTabPage(CDockTabPage* pPage)
    {
        if (!m_pLayout || count() < 1)
        {
            return;
        }

        int nNewCurrentIndex = currentIndex();
        int nRemoveIndex = m_pLayout->indexOf(pPage);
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
            // First we walk to the right to search for the next visible tab
            for (int i = nRemoveIndex + 1; i < count(); ++i)
            {
                if (tabPage(i)->isVisibleTo(this))
                {
                    nNewCurrentIndex = i - 1;
                    break;
                }
            }

            // If there is no visible tab right to this tab then we walk to
            // the left to find a visible tab
            if (nNewCurrentIndex < 0)
            {
                for (int i = (nRemoveIndex - 1); i >= 0; --i)
                {
                    if (tabPage(i)->isVisibleTo(this))
                    {
                        nNewCurrentIndex = i;
                        break;
                    }
                }
            }
        }

        m_pLayout->removeWidget(pPage);
        pPage->removeEventFilter(this);
        pPage->disconnect(this);

        if (nNewCurrentIndex != m_nCurrentTab)
        {
            setCurrentIndex(nNewCurrentIndex);
        }
        else
        {
            updateTabs();
        }

        updateGeometry();
    }

    int CDockTabControl::currentIndex() const
    {
        return m_nCurrentTab;
    }

    void CDockTabControl::setCurrentIndex(int nIndex)
    {
        if (nIndex == m_nCurrentTab)
        {
            return;
        }

        if (nIndex < -1 || nIndex > count() - 1)
        {
            return;
        }

        m_nCurrentTab = nIndex;
        updateTabs();
        updateGeometry();
    }

    void CDockTabControl::setTabControlActive(bool bActive)
    {
        for (int nIndex = 0; nIndex < count(); ++nIndex)
        {
            CDockTabPage* pPage = tabPage(nIndex);
            if (!pPage)
            {
                continue;
            }

            pPage->setTabControlActive(bActive);
        }

        if (m_bActivate != bActive)
        {
            m_bActivate = bActive;
            update();
        }
    }

    int CDockTabControl::count() const
    {
        if (m_pLayout)
        {
            return m_pLayout->count() - 1;
        }
        return 0;
    }

    CDockTabPage* CDockTabControl::tabPage(int nIndex) const
    {
        if (!m_pLayout || nIndex >= count() || nIndex < 0)
        {
            return NULL;
        }
        return qobject_cast<CDockTabPage*>(m_pLayout->itemAt(nIndex)->widget());
    }
}