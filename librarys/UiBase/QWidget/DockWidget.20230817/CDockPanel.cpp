#include "CDockPanel.h"
#include "CDockTabPage.h"
#include "CDockSplitter.h"
#include "CDockManager.h"
#include "CDockPanel.h"
#include "CDockBerth.h"
#include "CDockPreview.h"
#include "CDockContainer.h"
#include "IDockableWidget.h"
#include <utils/CommonFunc/commonFunc.h>

namespace LKB
{
    static unsigned int s_nActiveCounter = 0;

    /************************************************************************/
    /* class CDockPanel                                            */
    /************************************************************************/
    CDockPanel::CDockPanel(int nPanelGroupID, Qt::Orientation ott, QWidget* parent /*= NULL*/)
        : IDockWidget("lk_dockcontainer" , false, parent)
        //, m_orientation(ott)
        , m_nActiveCounter(0)
        , m_nVisibleDockContainerCount(-1)
        , m_areaStates(EArea_DefaultDock)
        , m_pRootSplitter(NULL)
        , m_pLayout(NULL)
        , m_pTopDockContainer(NULL)
        , m_bFloating(false)
    {
        CDockManager::instance()->registerDockPanel(this);

        m_pLayout = new QGridLayout();
        m_pLayout->setContentsMargins(0, 0, 0, 0);
        m_pLayout->setSpacing(0);
        setLayout(m_pLayout);
        createRootSplitter();
    }

    CDockPanel::~CDockPanel()
    {
        CDockManager::instance()->removeDockPanel(this);
    }

    CDockContainer* CDockPanel::addDockableWidget(IDockableWidget* pWidget, EDockAreaState eState, CDockContainer* pContainer /*= NULL*/)
    {
        removeDockableWidget(pWidget);

        if (pContainer)
        {
            return addWidgetToContainer(pWidget, pContainer, eState);
        }
        else
        {
            return addWidgetToPanel(pWidget, eState);
        }
    }

    void CDockPanel::removeDockableWidget(IDockableWidget* pWidget)
    {
        if (!pWidget)
        {
            return;
        }

        CDockContainer* pContainer = pWidget->dockContainer();
        if (pContainer)
        {
            pContainer->removeDockableWidget(pWidget);
        }
    }

    bool CDockPanel::event(QEvent* e)
    {
        if (e->type() == QEvent::WindowActivate
            || (e->type() == QEvent::Show && 0 == m_nActiveCounter))
        {
            m_nActiveCounter = ++s_nActiveCounter;
        }
        return IDockWidget::event(e);
    }

    void CDockPanel::addDockContainer(CDockContainer* pDockContainer, EDockAreaState state /*= EAREA_CENTERDOCK*/)
    {
        CDockPanel* pPanel = pDockContainer->dockPanel();
        if (pPanel && pPanel != this)
        {
            pPanel->removeDockContainer(pDockContainer);
        }

        addContainer(pDockContainer, state);
    }

    void CDockPanel::removeDockContainer(CDockContainer* pDockContainer)
    {
        if (!pDockContainer)
        {
            return;
        }

        pDockContainer->disconnect(this);
        m_dockContainers.removeAll(pDockContainer);

        // Remove are from parent splitter and recursively hide tree of parent
        // splitters if it has no visible content
        CDockSplitter* pSplitter = findParent<CDockSplitter*>(pDockContainer);
        pDockContainer->setParent(NULL);
        hideEmptyParentSplitters(pSplitter);

        // If splitter has more than 1 widgets, we are finished and can leave
        if (pSplitter->count() > 1)
        {
            // to be modify
            return;
        }

        // If this is the RootSplitter we need to remove empty splitters to
        // avoid too many empty splitters
        if (pSplitter == m_pRootSplitter)
        {
            // If splitter is empty, we are finished
            if (pSplitter->count() < 1)
            {
                pSplitter->hide();
                // to be modify
                return;
            }

            QWidget* pWidget = pSplitter->widget(0);
            QSplitter* pChildSplitter = qobject_cast<QSplitter*>(pWidget);
            // If the one and only content widget of the splitter is not a splitter
            // then we are finished
            if (!pChildSplitter)
            {
                // to be modify
                return;
            }

            // We replace the superfluous RootSplitter with the ChildSplitter
            pChildSplitter->setParent(NULL);
            QLayoutItem* pItem = m_pLayout->replaceWidget(pSplitter, pChildSplitter);
            m_pRootSplitter = pChildSplitter;
            LKP::safeDeletePtr(pItem);
        }
        else if (pSplitter->count() == 1)
        {
            QSplitter* pParentSplitter = findParent<QSplitter*>(pSplitter);
            const QList<int>& sizes = pParentSplitter->sizes();
            QWidget* pWidget = pSplitter->widget(0);
            pWidget->setParent(this);

            int nIndex = pParentSplitter->indexOf(pSplitter);
            pSplitter->setParent(NULL);
            pParentSplitter->insertWidget(nIndex, pWidget);
            pParentSplitter->setSizes(sizes);
        }
        LKP::safeDeletePtr(pSplitter);
    }

    CDockContainer* CDockPanel::dockContainerAt(const QPoint& ptGlobal) const
    {
        for (CDockContainer* pContainer : m_dockContainers)
        {
            if (pContainer && !pContainer->isHidden())
            {
                QRect ret = pContainer->rect();
                QPoint pnt = pContainer->mapFromGlobal(ptGlobal);
                if (ret.contains(pnt))
                {
                    return pContainer;
                }
            }
        }
        return NULL;
    }

    CDockContainer* CDockPanel::dockContainer(int nIndex) const
    {
        if (m_dockContainers.size() > nIndex)
        {
            return m_dockContainers[nIndex];
        }
        return NULL;
    }

    bool CDockPanel::isFloating() const
    {
        return m_bFloating;
    }

    int CDockPanel::dockContainerCount() const
    {
        return m_dockContainers.size();
    }

    int CDockPanel::visibleDockContainerCount() const
    {
        int ret = 0;
        for (const CDockContainer* pContainer : m_dockContainers)
        {
            if (pContainer)
            {
                ret += pContainer->isHidden() ? 0 : 1;
            }
        }
        return ret;
    }

    void CDockPanel::dropPreviewWidget(IDockPreview* pPreview, const QPoint& ptTarget)
    {
        if (!pPreview)
        {
            return;
        }

        bool bDropped = false;
        IDockableWidget* pSingleDroppedDockWidget = pPreview->topLevelDockableWidget();
        IDockableWidget* pSingleDockWidget = topLevelDockableWidget();
        CDockContainer* pContainer = dockContainerAt(ptTarget);
        EDockAreaState eDropState = EArea_DefaultDock;
        EDockAreaState eBorderState = CDockManager::instance()->borderState(false);

        if (pContainer)
        {
            CDockBerth* pCenterBerth = CDockManager::instance()->centerBerth();
            pCenterBerth->setAllowedAreaStates(pContainer->allowedStates());
            eDropState = pCenterBerth->showBerth(pCenterBerth);
            if (EArea_DefaultDock != eBorderState
                && eBorderState != eDropState)
            {
                eDropState = EArea_DefaultDock;
            }

            if (EArea_DefaultDock != eDropState)
            {
                dropIntoContainer(pPreview, pContainer, eDropState);
                bDropped = true;
            }
        }

        // mouse is over container
        if (EArea_DefaultDock == eDropState)
        {
            eDropState = eBorderState;
            if (EArea_DefaultDock != eDropState)
            {
                dropIntoPanel(pPreview, eDropState);
                bDropped = true;
            }
        }

        if (bDropped)
        {
            pPreview->hideAndDeleteLater();

            // If we dropped a floating widget with only one single dock widget, then we
            // drop a top level widget that changes from floating to docked now
            //CDockWidget::emitTopLevelEventForWidget(SingleDroppedDockWidget, false);

            // If there was a top level widget before the drop, then it is not top
            // level widget anymore
            //CDockWidget::emitTopLevelEventForWidget(SingleDockWidget, false);
        }

        window()->activateWindow();
        if (pSingleDroppedDockWidget)
        {
            //CDockManager::instance()->notifyWidgetOrAreaRelocation(pSingleDroppedDockWidget);
        }
        //CDockManager::instance()->notifyFloatingWidgetDrop(pPreview);
    }

    int CDockPanel::activeCounter() const
    {
        return m_nActiveCounter;
    }

    bool CDockPanel::isInFrontOf(CDockPanel* pPanel)
    {
        if (!pPanel)
        {
            return true;
        }
        return this->activeCounter() > pPanel->activeCounter();
    }

    EDockAreaStates CDockPanel::allowStates() const
    {
        return m_areaStates;
    }

    void CDockPanel::setAllowStates(EDockAreaStates states)
    {
        m_areaStates = states;
    }

    QSplitter* CDockPanel::rootSplitter() const
    {
        return m_pRootSplitter;
    }

    IDockPreview* CDockPanel::dockPreview() const
    {
        return findParent<IDockPreview*>(this);
    }

    IDockableWidget* CDockPanel::topLevelDockableWidget() const
    {
        CDockContainer* pTopLevelConatiner = topLevelDockContainer();
        if (!pTopLevelConatiner)
        {
            return NULL;
        }

        const QList<IDockableWidget*>& widgets = pTopLevelConatiner->visibleDockableWidgets();
        if (widgets.count() != 1)
        {
            return NULL;
        }

        return widgets[0];
    }

    QList<CDockContainer*> CDockPanel::visibleDockContainers() const
    {
        QList<CDockContainer*> results;
        for (CDockContainer* pContainer : m_dockContainers)
        {
            if (pContainer && !pContainer->isHidden())
            {
                results.append(pContainer);
            }
        }
        return results;
    }

    QList<IDockableWidget*> CDockPanel::dockableWidgets() const
    {
        QList<IDockableWidget*> results;
        for (CDockContainer* pContainer : m_dockContainers)
        {
            if (pContainer && !pContainer->isHidden())
            {
                results.append(pContainer->dockableWidgets());
            }
        }
        return results;
    }

    QList<IDockableWidget*> CDockPanel::visibleDockableWidgets() const
    {
        QList<IDockableWidget*> results;
        for (CDockContainer* pContainer : m_dockContainers)
        {
            if (pContainer && !pContainer->isHidden())
            {
                results.append(pContainer->visibleDockableWidgets());
            }
        }
        return results;
    }

    void CDockPanel::transferWidget(QWidget* pWidget, EDockAreaState eState, CDockContainer* pTargetContainer)
    {
        IDockableWidget* pTopDockWidget = topLevelDockableWidget();
        if (pTargetContainer)
        {
            moveToNewContainer(pWidget, pTargetContainer, eState);
        }
        else
        {
            moveToPanel(pWidget, eState);
        }

        // If there was a top level widget before the drop, then it is not top
        // level widget anymore
        //CDockWidget::emitTopLevelEventForWidget(SingleDockWidget, false);

        window()->activateWindow();
        //d->DockManager->notifyWidgetOrAreaRelocation(Widget);
    }

    void CDockPanel::insertWidgetIntoSplitter(QSplitter* pSplitter, QWidget* pWidget, bool bAppend)
    {
        if (pSplitter)
        {
            if (bAppend)
            {
                pSplitter->addWidget(pWidget);
            }
            else
            {
                pSplitter->insertWidget(0, pWidget);
            }
        }
    }

    void CDockPanel::dropIntoPanel(IDockPreview* pPreview, EDockAreaState eState)
    {
        if (!pPreview || !pPreview->dockPanel())
        {
            return;
        }

        CDockInsertParam insertParam = dockAreaInsertParameters(eState);
        CDockPanel* pPanel = pPreview->dockPanel();
        QList<CDockContainer*> containers = pPanel->findChildren<CDockContainer*>(QString(), Qt::FindChildrenRecursively);
        QSplitter* pSplitter = m_pRootSplitter;

        if (m_dockContainers.count() <= 1)
        {
            pSplitter->setOrientation(insertParam.orientation());
        }
        else if (pSplitter->orientation() != insertParam.orientation())
        {
            QSplitter* pNewSplitter = newSplitter(insertParam.orientation());
            QLayoutItem* pItem = m_pLayout->replaceWidget(pSplitter, pNewSplitter);
            pNewSplitter->addWidget(pSplitter);
            pSplitter = pNewSplitter;
            LKP::safeDeletePtr(pItem);
        }

        // Now we can insert the floating widget content into this container
        QSplitter* pFloatingSplitter = pPanel->rootSplitter();
        if (!pFloatingSplitter)
        {
            return;
        }
        else if (pFloatingSplitter->count() == 1)
        {
            insertWidgetIntoSplitter(pSplitter, pFloatingSplitter->widget(0), insertParam.append());
        }
        else if (pFloatingSplitter->orientation() == insertParam.orientation())
        {
            int nInsertIndex = insertParam.append() ? pSplitter->count() : 0;
            while (pFloatingSplitter->count() > 0)
            {
                pSplitter->insertWidget(nInsertIndex++, pFloatingSplitter->widget(0));
            }
        }
        else
        {
            insertWidgetIntoSplitter(pSplitter, pFloatingSplitter, insertParam.append());
        }

        m_pRootSplitter = pSplitter;
        addDockContainersToList(containers);

        // If we dropped the floating widget into the main dock container that does
        // not contain any dock widgets, then splitter is invisible and we need to
        // show it to display the docked widgets
        if (!pSplitter->isVisible())
        {
            pSplitter->show();
        }
    }

    void CDockPanel::dropIntoContainerOfCenter(IDockPreview* pPreview, CDockContainer* pConatiner)
    {
        if (!pPreview || !pConatiner)
        {
            return;
        }

        CDockPanel* pPanel = pPreview->dockPanel();
        if (!pPanel)
        {
            return;
        }

        // If the floating widget contains only one single dock are, then the
        // current dock widget of the dock area will also be the future current
        // dock widget in the drop area.
        int nNewCurrentIndex = -1;
        CDockContainer* pTopContainer = pPanel->topLevelDockContainer();
        if (pTopContainer)
        {
            nNewCurrentIndex = pTopContainer->currentIndex();
        }

        const QList<IDockableWidget*>& widgets = pPanel->dockableWidgets();
        for (int nIndex = 0; nIndex < widgets.count(); ++nIndex)
        {
            IDockableWidget* pWidget = widgets[nIndex];
            pConatiner->insertDockableWidget(nIndex, pWidget, false);
            // If the floating widget contains multiple visible dock areas, then we
            // simply pick the first visible open dock widget and make it
            // the current one.
            if (nNewCurrentIndex < 0 && !pWidget->isHidden())
            {
                nNewCurrentIndex = nIndex;
            }
        }

        pConatiner->setCurrentIndex(nNewCurrentIndex);
        pConatiner->updateTitleBarVisibility();
    }

    void CDockPanel::dropIntoContainer(IDockPreview* pPreview, CDockContainer* pConatiner, EDockAreaState eState)
    {
        // Dropping into center means all dock widgets in the dropped floating
        // widget will become tabs of the drop area
        if (EArea_CenterDock == eState)
        {
            dropIntoContainerOfCenter(pPreview, pConatiner);
            return;
        }

        if (!pPreview)
        {
            return;
        }

        CDockInsertParam insertParam = dockAreaInsertParameters(eState);
        QList<CDockContainer*> containers = pPreview->dockPanel()->findChildren<CDockContainer*>(QString(), Qt::FindChildrenRecursively);
        QSplitter* pTargetSplitter = findParent<QSplitter*>(pConatiner);

        if (!pTargetSplitter)
        {
            QSplitter* pSplitter = newSplitter(insertParam.orientation());
            m_pLayout->replaceWidget(pConatiner, pSplitter);
            pSplitter->addWidget(pConatiner);
            pTargetSplitter = pSplitter;
        }

        int nIndex = pTargetSplitter->indexOf(pConatiner);
        QWidget* pWidget = pPreview->dockPanel()->findChild<QWidget*>(QString(), Qt::FindDirectChildrenOnly);
        QSplitter* pPreviewSplitter = qobject_cast<QSplitter*>(pWidget);
        if (!pPreviewSplitter)
        {
            return;
        }

        if (pTargetSplitter->orientation() == insertParam.orientation())
        {
            QList<int> sizes = pTargetSplitter->sizes();
            bool bAdjustSplitterSizes = true;
            int nTargetSize = (insertParam.orientation() == Qt::Horizontal) ? pConatiner->width() : pConatiner->height();

            if (pPreviewSplitter->orientation() != insertParam.orientation()
                && pPreviewSplitter->count() > 1)
            {
                pTargetSplitter->insertWidget(nIndex + insertParam.insertOffset(), pWidget);
            }
            else
            {
                bAdjustSplitterSizes = (pPreviewSplitter->count() == 1);
                int nInsertIndex = nIndex + insertParam.insertOffset();
                while (pPreviewSplitter->count() > 0)
                {
                    pTargetSplitter->insertWidget(nInsertIndex++, pPreviewSplitter->widget(0));
                }
            }

            if (bAdjustSplitterSizes)
            {
                int nSize = (nTargetSize - pTargetSplitter->handleWidth()) / 2;
                sizes[nIndex] = nSize;
                sizes.insert(nIndex, nSize);
                pTargetSplitter->setSizes(sizes);
            }
        }
        else
        {
            QList<int> newSplitterSizes;
            bool bAdjustSplitterSizes = true;
            int nTargetSize = (insertParam.orientation() == Qt::Horizontal) ? pConatiner->width() : pConatiner->height();
            QSplitter* pNewSplitter = newSplitter(insertParam.orientation());
            if ((pPreviewSplitter->orientation() != insertParam.orientation()) && pPreviewSplitter->count() > 1)
            {
                pNewSplitter->addWidget(pWidget);
            }
            else
            {
                bAdjustSplitterSizes = (pPreviewSplitter->count() == 1);
                while (pPreviewSplitter->count())
                {
                    pNewSplitter->addWidget(pPreviewSplitter->widget(0));
                }
            }

            // Save the sizes before insertion and restore it later to prevent
            // shrinking of existing area
            QList<int> sizes = pTargetSplitter->sizes();
            insertWidgetIntoSplitter(pNewSplitter, pConatiner, !insertParam.append());
            if (bAdjustSplitterSizes)
            {
                int nSize = nTargetSize / 2;
                pNewSplitter->setSizes({ nSize, nSize });
            }
            pTargetSplitter->insertWidget(nIndex, pNewSplitter);
            pTargetSplitter->setSizes(sizes);
        }

        addDockContainersToList(containers);
    }

    void CDockPanel::moveIntoCenterOfContainer(QWidget* pWidget, CDockContainer* pTargetConatiner)
    {
        IDockableWidget* pTransferWidget = qobject_cast<IDockableWidget*>(pWidget);
        if (pTransferWidget)
        {
            CDockContainer* pOldContainer = pTransferWidget->dockContainer();
            if (pOldContainer == pTargetConatiner)
            {
                return;
            }

            if (pOldContainer)
            {
                pOldContainer->removeDockableWidget(pTransferWidget);
            }
            pTargetConatiner->insertDockableWidget(0, pTransferWidget, true);
            pTargetConatiner->updateTitleBarVisibility();
            return;
        }

        CDockContainer* pTransferContainer = qobject_cast<CDockContainer*>(pWidget);
        if (pTransferContainer)
        {
            const QList<IDockableWidget*>& widgets = pTransferContainer->dockableWidgets();
            int nCurrentIndex = pTransferContainer->currentIndex();
            for (int i = 0; i < widgets.count(); ++i)
            {
                IDockableWidget* pDockableWidget = widgets[i];
                pTargetConatiner->insertDockableWidget(i, pDockableWidget, false);
            }
            pTargetConatiner->setCurrentIndex(nCurrentIndex);
            pTransferContainer->dockPanel()->removeDockContainer(pTransferContainer);
            pTransferContainer->deleteLater();
            pTargetConatiner->updateTitleBarVisibility();
        }
    }

    void CDockPanel::moveToNewContainer(QWidget* pWidget, CDockContainer* pTargetConatiner, EDockAreaState state)
    {
        // Dropping into center means all dock widgets in the dropped floating
        // widget will become tabs of the drop area
        if (EArea_CenterDock == state)
        {
            moveIntoCenterOfContainer(pWidget, pTargetConatiner);
            return;
        }

        CDockContainer* pNewContainer = NULL;;
        IDockableWidget* pTransferWidget = qobject_cast<IDockableWidget*>(pWidget);
        if (pTransferWidget)
        {
            pNewContainer = new CDockContainer(m_nPanelGroupID, this);
            CDockContainer* pOldConatainer = pTransferWidget->dockContainer();
            if (pOldConatainer)
            {
                pOldConatainer->removeDockableWidget(pTransferWidget);
            }
            pNewContainer->addDockableWidget(pTransferWidget);
        }
        else
        {
            CDockContainer* pTransferContainer = qobject_cast<CDockContainer*>(pWidget);
            if (pTransferContainer)
            {
                pTransferContainer->dockPanel()->removeDockContainer(pTransferContainer);
                pNewContainer = pTransferContainer;
            }
        }

        if (!pNewContainer)
        {
            return;
        }

        CDockInsertParam insertParam = dockAreaInsertParameters(state);
        CDockSplitter* pTargetSplitter = findParent<CDockSplitter*>(pTargetConatiner);
        int nContainerIndex = pTargetSplitter->indexOf(pTargetConatiner);
        QList<int> szTarget = pTargetSplitter->sizes();
        if (pTargetSplitter->orientation() == insertParam.orientation())
        {
            int nTargetConatinerSize = (insertParam.orientation() == Qt::Horizontal) ? pTargetConatiner->width() : pTargetConatiner->height();
            pTargetSplitter->insertWidget(nContainerIndex + insertParam.insertOffset(), pNewContainer);
            int nSize = (nTargetConatinerSize - pTargetSplitter->handleWidth()) / 2;
            szTarget[nContainerIndex] = nSize;
            szTarget.insert(nContainerIndex, nSize);
        }
        else
        {
            int nTargetContainerSize = (insertParam.orientation() == Qt::Horizontal) ? pTargetConatiner->width() : pTargetConatiner->height();
            CDockSplitter* pNewSplitter = newSplitter(insertParam.orientation());
            pNewSplitter->addWidget(pTargetConatiner);
            insertWidgetIntoSplitter(pNewSplitter, pNewContainer, insertParam.append());

            int nSize = nTargetContainerSize / 2;
            pNewSplitter->setSizes({ nSize, nSize });
            pTargetSplitter->insertWidget(nContainerIndex, pNewSplitter);
        }

        pTargetSplitter->setSizes(szTarget);
        addDockContainersToList({ pNewContainer });
    }

    void CDockPanel::moveToPanel(QWidget* pWidget, EDockAreaState state)
    {
        CDockContainer* pNewContainer = NULL;
        IDockableWidget* pDockableWidget = qobject_cast<IDockableWidget*>(pWidget);
        if (pDockableWidget)
        {
            pNewContainer = new CDockContainer(m_nPanelGroupID, this);
            CDockContainer* pOldContainer = pDockableWidget->dockContainer();
            if (pOldContainer)
            {
                pOldContainer->removeDockableWidget(pDockableWidget);
            }
            pNewContainer->addDockableWidget(pDockableWidget);
        }
        else
        {
            CDockContainer* pDockContainer = qobject_cast<CDockContainer*>(pWidget);
            if (pDockContainer)
            {
                // We check, if we insert the dropped widget into the same place that
                // it already has and do nothing, if it is the same place. It would
                // also work without this check, but it looks nicer with the check
                // because there will be no layout updates
                CDockSplitter* pSplitter = findParent<CDockSplitter*>(pDockContainer);
                CDockInsertParam insertParam = dockAreaInsertParameters(state);
                if (pSplitter == m_pRootSplitter && insertParam.orientation() == pSplitter->orientation())
                {
                    if (insertParam.append() && pSplitter->lastWidget() == pDockContainer)
                    {
                        return;
                    }
                    else if (!insertParam.append() && pSplitter->firstWidget() == pDockContainer)
                    {
                        return;
                    }
                }
                pDockContainer->dockPanel()->removeDockContainer(pDockContainer);
                pNewContainer = pDockContainer;
            }
        }

        addDockContainer(pNewContainer, state);
        //LastAddedAreaCache[areaIdToIndex(area)] = NewDockArea;
    }

    void CDockPanel::addDockContainersToList(const QList<CDockContainer*> containers)
    {
        int nCountBefore = m_dockContainers.count();
        int nNewAreaCount = containers.count();
        appendDockContainers(containers);

        // If the user dropped a floating widget that contains only one single
        // visible dock area, then its title bar button TitleBarButtonUndock is
        // likely hidden. We need to ensure, that it is visible
        /*for (CDockContainer* pContainer : containers)
        {
            pContainer->setTitleBarButtonVisiable(TitleBarButtonUndock, true);
            pContainer->setTitleBarButtonVisiable(TitleBarButtonClose, true);
        }*/

        // We need to ensure, that the dock area title bar is visible. The title bar
        // is invisible, if the dock are is a single dock area in a floating widget.
        if (1 == nCountBefore)
        {
            m_dockContainers.at(0)->updateTitleBarVisibility();
        }

        if (1 == nNewAreaCount)
        {
            m_dockContainers.last()->updateTitleBarVisibility();
        }

        //onVisibleDockContainerCountChanged();

        emit sigDockContainerAdded();
    }

    void CDockPanel::appendDockContainers(const QList<CDockContainer*> containers)
    {
        for (CDockContainer* pContainer : containers)
        {
            if (pContainer)
            {
                m_dockContainers.append(containers);
                connect(pContainer, SIGNAL(sigViewToggled(bool)), this, SLOT(slotDockDockViewToggled(bool)));
            }
        }
    }

    CDockContainer* CDockPanel::addWidgetToPanel(IDockableWidget* pWidget, EDockAreaState state)
    {
        CDockContainer* pNewContainer = new CDockContainer(m_nPanelGroupID, this);
        pNewContainer->addDockableWidget(pWidget);
        addContainer(pNewContainer, state);
        pNewContainer->updateTitleBarVisibility();
        //LastAddedAreaCache[areaIdToIndex(area)] = NewDockArea;
        return pNewContainer;
    }

    void CDockPanel::addContainer(CDockContainer* pDockContainer, EDockAreaState state)
    {
        if (!m_pRootSplitter)
        {
            return;
        }

        const CDockInsertParam& insertParam = dockAreaInsertParameters(state);
        // As long as we have only one dock area in the splitter we can adjust
        // its orientation
        if (m_dockContainers.count() <= 1)
        {
            m_pRootSplitter->setOrientation(insertParam.orientation());
        }

        QSplitter* pSplitter = m_pRootSplitter;
        if (pSplitter->orientation() == insertParam.orientation())
        {
            insertWidgetIntoSplitter(pSplitter, pDockContainer, insertParam.append());
            if (pSplitter->isHidden())
            {
                pSplitter->show();
            }
        }
        else
        {
            QSplitter* pNewSplitter = newSplitter(insertParam.orientation());
            if (insertParam.append())
            {
                QLayoutItem* pItem = m_pLayout->replaceWidget(pSplitter, pNewSplitter);
                pNewSplitter->addWidget(pSplitter);
                pNewSplitter->addWidget(pDockContainer);
                LKP::safeDeletePtr(pItem);
            }
            else
            {
                pNewSplitter->addWidget(pDockContainer);
                QLayoutItem* pItem = m_pLayout->replaceWidget(pSplitter, pNewSplitter);
                pNewSplitter->addWidget(pSplitter);
                LKP::safeDeletePtr(pItem);
            }
            m_pRootSplitter = pNewSplitter;
        }
        addDockContainersToList({ pDockContainer });
    }

    CDockContainer* CDockPanel::addWidgetToContainer(IDockableWidget* pWidget, CDockContainer* pDockContainer, EDockAreaState state)
    {
        if (EArea_CenterDock == state)
        {
            pDockContainer->addDockableWidget(pWidget);
            pDockContainer->updateTitleBarVisibility();
            return pDockContainer;
        }

        CDockContainer* pNewContainer = new CDockContainer(m_nPanelGroupID, this);
        pNewContainer->addDockableWidget(pWidget);
        CDockInsertParam insertParam = dockAreaInsertParameters(state);

        QSplitter* pTargetSplitter = findParent<QSplitter*>(pDockContainer);
        int nIndex = pTargetSplitter->indexOf(pDockContainer);
        if (pTargetSplitter->orientation() == insertParam.orientation())
        {
            pTargetSplitter->insertWidget(nIndex + insertParam.insertOffset(), pNewContainer);

            // do nothing, if flag is not enabled
            if (CDockManager::testAttribute(EAB_EqualSplitOnInsertion))
            {
                //adjustSplitterSizesOnInsertion(TargetAreaSplitter);
            }
        }
        else
        {
            QList<int> targetSizes = pTargetSplitter->sizes();
            QSplitter* pNewSplitter = newSplitter(insertParam.orientation());
            pNewSplitter->addWidget(pDockContainer);

            insertWidgetIntoSplitter(pNewSplitter, pNewContainer, insertParam.append());
            pTargetSplitter->insertWidget(nIndex, pNewSplitter);
            if (CDockManager::testAttribute(EAB_EqualSplitOnInsertion))
            {
                pTargetSplitter->setSizes(targetSizes);
                //adjustSplitterSizesOnInsertion(NewSplitter);
            }
        }

        addDockContainersToList({ pNewContainer });
        return pNewContainer;
    }

    bool CDockPanel::handleEvent(int nEventID, int nSenderID /* = 0 */, int nIntParam /* = 0 */, QString qsParam /* = "" */, void* pParam /* = NULL */)
    {
        switch (nEventID)
        {
        case EVT_TRANSPORT_MOUSE_MOVE:
            /*{
                bool bRes = false;
                CWidgetMouseEventParam* pMouseParam = static_cast<CWidgetMouseEventParam*>(pParam);
                if (NULL != pMouseParam && NULL != pMouseParam->m_pSender && NULL != pMouseParam->m_pEvent)
                {
                    QPoint ptLocal = mapFromGlobal(pMouseParam->m_pSender->mapToGlobal(pMouseParam->m_pEvent->pos()));
                    for (int iRect = 0; iRect < getDragRectCount(); iRect++)
                    {
                        QRect rt = getDragRect(iRect, DOCK_CONTAINER_SPLITTER_DRAG_WIDTH);
                        if (rt.contains(ptLocal))
                        {
                            pMouseParam->m_pSender->setCursor(Qt::Horizontal == m_orientation ? Qt::SplitHCursor : Qt::SplitVCursor);
                            pMouseParam->m_bCursorChanged = true;
                            pMouseParam->m_bProcMouseEvent = false;
                            bRes = true;
                            break;
                        }
                    }
                }
                return bRes;
            }*/

        //case EVT_TRANSPORT_MOUSE_PRESS:
        //    {
        //        bool bRes = false;
        //        CBaseWidgetMouseEventParam* pMouseParam = static_cast<CBaseWidgetMouseEventParam*>(pParam);
        //        if (NULL != pMouseParam && NULL != pMouseParam->m_pSender && NULL != pMouseParam->m_pEvent)
        //        {
        //            QPoint ptLocal = mapFromGlobal(pMouseParam->m_pSender->mapToGlobal(pMouseParam->m_pEvent->pos()));
        //            for (int iRect = 0; iRect < getDragRectCount(); iRect++)
        //            {
        //                QRect rt = getDragRect(iRect, DOCK_CONTAINER_SPLITTER_DRAG_WIDTH);
        //                if (rt.contains(ptLocal))
        //                {
        //                    pMouseParam->m_bProcMouseEvent = false;
        //                    m_bDragging = true;
        //                    m_iBorderDragging = iRect;
        //                    m_nOffsetDragging = (Qt::Horizontal == m_orientation)
        //                        ? (ptLocal.x() - rt.left())
        //                        : (ptLocal.y() - rt.top());
        //                    grabMouseSafely();
        //                    bRes = true;
        //                    break;
        //                }
        //            }
        //        }
        //        return bRes;
        //    }

        default:
            break;
        }
        return IDockWidget::handleEvent(nEventID, nSenderID, nIntParam, qsParam, pParam);
    }

    void CDockPanel::slotDockDockViewToggled(bool bVisible)
    {
        CDockContainer* pContainer = qobject_cast<CDockContainer*>(sender());
        m_nVisibleDockContainerCount += bVisible ? 1 : -1;
        onVisibleDockContainerCountChanged();
        emit sigContainerViewToggled(pContainer, bVisible);
    }

    void CDockPanel::onVisibleDockContainerCountChanged()
    {
        CDockContainer* pTopContainer = topLevelDockContainer();

        /*if (pTopContainer)
        {
            m_pTopDockContainer = pTopContainer;
            pTopContainer->setTitleBarButtonVisiable(TitleBarButtonUndock, !isFloating());
            pTopContainer->setTitleBarButtonVisiable(TitleBarButtonClose, !isFloating());
        }
        else if (m_pTopDockContainer)
        {
            m_pTopDockContainer->setTitleBarButtonVisiable(TitleBarButtonUndock, true);
            m_pTopDockContainer->setTitleBarButtonVisiable(TitleBarButtonClose, true);
            m_pTopDockContainer = NULL;
        }*/
    }

    void CDockPanel::createRootSplitter()
    {
        if (m_pRootSplitter)
        {
            return;
        }

        m_pRootSplitter = newSplitter(Qt::Horizontal);
        if (m_pLayout)
        {
            m_pLayout->addWidget(m_pRootSplitter);
        }
    }

    CDockSplitter* CDockPanel::newSplitter(Qt::Orientation orientation, QWidget* parent /*= NULL*/)
    {
        CDockSplitter* pSplitter = new CDockSplitter(orientation, parent);
        pSplitter->setOpaqueResize(CDockManager::instance()->testAttribute(EAB_OpaqueSplitterResize));
        pSplitter->setChildrenCollapsible(false);
        return pSplitter;
    }

    CDockContainer* CDockPanel::topLevelDockContainer() const
    {
        const QList<CDockContainer*>& containers = openedDockContainers();
        if (containers.count() != 1)
        {
            return NULL;
        }
        return containers[0];
    }

    QList<CDockContainer*> CDockPanel::openedDockContainers() const
    {
        QList<CDockContainer*> results;
        for (CDockContainer* pContainer : m_dockContainers)
        {
            if (pContainer && !pContainer->isHidden())
            {
                results.append(pContainer);
            }
        }
        return results;
    }

}