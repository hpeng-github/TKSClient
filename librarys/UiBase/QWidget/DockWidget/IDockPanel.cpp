#include "IDockPanel.h"

#include "IDockManager.h"
#include "CDockArea.h"
#include "IDockableWidget.h"
#include "CDockingStateReader.h"
#include "CFloatingPanel.h"
#include "CDockOverlay.h"

#include "CDockSplitter.h"
#include "CDockTabPage.h"
#include "CDockTitleBar.h"
#include "CDockFocusController.h"
#include "CAutoHidePanel.h"
#include "CAutoHideSideBar.h"
#include "CAutoHideTab.h"

#include <functional>
#include <iostream>

#if QT_VERSION < 0x050900

inline char toHexLower(uint value)
{
    return "0123456789abcdef"[value & 0xF];
}

QByteArray qByteArrayToHex(const QByteArray& src, char separator)
{
    if (src.size() == 0)
        return QByteArray();

    const r_int32 length = separator ? (src.size() * 3 - 1) : (src.size() * 2);
    QByteArray hex(length, Qt::Uninitialized);
    char* hexData = hex.data();
    const uchar* data = reinterpret_cast<const uchar*>(src.data());
    for (r_int32 i = 0, o = 0; i < src.size(); ++i) {
        hexData[o++] = toHexLower(data[i] >> 4);
        hexData[o++] = toHexLower(data[i] & 0xf);

        if ((separator) && (o < length))
            hexData[o++] = separator;
    }
    return hex;
}
#endif

namespace tkb
{
    static r_uint32 zOrderCounter = 0;

    enum eDropMode
    {
        DropModeIntoArea,///< drop widget into a dock area
        DropModeIntoContainer,///< drop into container
        DropModeInvalid///< invalid mode - do not drop
    };

    static r_int32 areaIdToIndex(EDockAreaState area)
    {
        switch (area)
        {
        case Area_Left: return 0;
        case Area_Right: return 1;
        case Area_Top: return 2;
        case Area_Bottom: return 3;
        case Area_Center: return 4;
        default:
            return 4;
        }
    }

    static void insertWidgetIntoSplitter(QSplitter* pSplitter, QWidget* pWidget, bool Append)
    {
        if (Append)
        {
            pSplitter->addWidget(pWidget);
        }
        else
        {
            pSplitter->insertWidget(0, pWidget);
        }
    }

    class IDockPanelPrivate
    {
    public:
        IDockPanelPrivate(IDockPanel* _this)
            : impl(_this)
            , m_nzOrderIndex(0)
            , m_nVisibleDockAreaCount(-1)
            , m_bFloating(false)
            , m_bDelayedAutoHideShow(false)
            , m_pLayout(nullptr)
            , m_pRootSplitter(nullptr)
            , m_pDelayedAutoHideTab(nullptr)
            , m_pTopLevelDockContainer(nullptr)
        {
            std::fill(std::begin(m_lastAddedAreaCache), std::end(m_lastAddedAreaCache), nullptr);
            m_delayedAutoHideTimer.setSingleShot(true);
            m_delayedAutoHideTimer.setInterval(500);
            QObject::connect(&m_delayedAutoHideTimer, &QTimer::timeout, [this]() {
                QPoint ptGlobal = m_pDelayedAutoHideTab->mapToGlobal(QPoint(0, 0));
                qApp->sendEvent(m_pDelayedAutoHideTab, new QMouseEvent(QEvent::MouseButtonPress,
                    QPoint(0, 0), ptGlobal, Qt::LeftButton, { Qt::LeftButton }, Qt::NoModifier));
                });
        }

        CDockArea* addDockWidgetToArea(EDockAreaState area, IDockableWidget* pDockwidget)
        {
            CDockArea* pNewDockContainer = new CDockArea(m_pDockManager, impl);
            pNewDockContainer->addDockWidget(pDockwidget);
            addDockArea(pNewDockContainer, area);
            pNewDockContainer->updateTitleBarVisibility();
            m_lastAddedAreaCache[areaIdToIndex(area)] = pNewDockContainer;
            return pNewDockContainer;
        }

        CDockArea* addDockWidgetToDockArea(EDockAreaState area, IDockableWidget* pDockwidget, CDockArea* pTargetDockContainer, r_int32 nIndex = -1)
        {
            if (Area_Center == area)
            {
                pTargetDockContainer->insertDockWidget(nIndex, pDockwidget);
                pTargetDockContainer->updateTitleBarVisibility();
                return pTargetDockContainer;
            }

            CDockArea* pNewDockContainer = new CDockArea(m_pDockManager, impl);
            pNewDockContainer->addDockWidget(pDockwidget);
            CDockInsertParam insertParam = dockAreaInsertParameters(area);

            QSplitter* pTargetAreaSplitter = findParent<QSplitter*>(pTargetDockContainer);
            r_int32 nTagIndex = pTargetAreaSplitter->indexOf(pTargetDockContainer);
            if (pTargetAreaSplitter->orientation() == insertParam.orientation())
            {
                pTargetAreaSplitter->insertWidget(nTagIndex + insertParam.insertOffset(), pNewDockContainer);
                updateSplitterHandles(pTargetAreaSplitter);
                // do nothing, if flag is not enabled
                if (CDockConfig::testAttribute(Attr_EqualSplit))
                {
                    adjustSplitterSizesOnInsertion(pTargetAreaSplitter);
                }
            }
            else
            {
                QList<r_int32> targetAreaSizes = pTargetAreaSplitter->sizes();
                QSplitter* pNewSplitter = newSplitter(insertParam.orientation());
                pNewSplitter->addWidget(pTargetDockContainer);

                insertWidgetIntoSplitter(pNewSplitter, pNewDockContainer, insertParam.append());
                updateSplitterHandles(pNewSplitter);
                pTargetAreaSplitter->insertWidget(nTagIndex, pNewSplitter);
                updateSplitterHandles(pTargetAreaSplitter);
                if (CDockConfig::testAttribute(Attr_EqualSplit))
                {
                    pTargetAreaSplitter->setSizes(targetAreaSizes);
                    adjustSplitterSizesOnInsertion(pNewSplitter);
                }
            }

            addDockAreasToList({ pNewDockContainer });
            return pNewDockContainer;
        }

        void addDockArea(CDockArea* pNewDockContainer, EDockAreaState area = Area_Center)
        {
            CDockInsertParam insertParam = dockAreaInsertParameters(area);
            // As long as we have only one dock area in the splitter we can adjust
            // its orientation
            if (m_dockContainers.count() <= 1)
            {
                m_pRootSplitter->setOrientation(insertParam.orientation());
            }

            QSplitter* pSplitter = m_pRootSplitter;
            if (pSplitter->orientation() == insertParam.orientation())
            {
                insertWidgetIntoSplitter(pSplitter, pNewDockContainer, insertParam.append());
                updateSplitterHandles(pSplitter);
                if (pSplitter->isHidden())
                {
                    pSplitter->show();
                }
            }
            else
            {
                CDockSplitter* pNewSplitter = newSplitter(insertParam.orientation());
                if (insertParam.append())
                {
                    QLayoutItem* pItem = m_pLayout->replaceWidget(pSplitter, pNewSplitter);
                    pNewSplitter->addWidget(pSplitter);
                    pNewSplitter->addWidget(pNewDockContainer);
                    updateSplitterHandles(pNewSplitter);
                    tku::safeDeletePtr(pItem);
                }
                else
                {
                    pNewSplitter->addWidget(pNewDockContainer);
                    QLayoutItem* pItem = m_pLayout->replaceWidget(pSplitter, pNewSplitter);
                    pNewSplitter->addWidget(pSplitter);
                    updateSplitterHandles(pNewSplitter);
                    tku::safeDeletePtr(pItem);
                }
                m_pRootSplitter = pNewSplitter;
            }

            addDockAreasToList({ pNewDockContainer });
        }

        void dropIntoContainer(CFloatingPanel* pFloatingWidget, EDockAreaState area)
        {
            CDockInsertParam insertParam = dockAreaInsertParameters(area);
            IDockPanel* pFloatingDockPanel = pFloatingWidget->dockPanel();
            QList<CDockArea*> newDockContainers = pFloatingDockPanel->findChildren<CDockArea*>(QString(), Qt::FindChildrenRecursively);
            CDockSplitter* pSplitter = m_pRootSplitter;

            if (m_dockContainers.count() <= 1)
            {
                pSplitter->setOrientation(insertParam.orientation());
            }
            else if (pSplitter->orientation() != insertParam.orientation())
            {
                CDockSplitter* pNewSplitter = newSplitter(insertParam.orientation());
                QLayoutItem* pItem = m_pLayout->replaceWidget(pSplitter, pNewSplitter);
                pNewSplitter->addWidget(pSplitter);
                updateSplitterHandles(pNewSplitter);
                pSplitter = pNewSplitter;
                tku::safeDeletePtr(pItem);
            }

            // Now we can insert the floating widget content into this container
            QSplitter* pFloatingSplitter = pFloatingDockPanel->rootSplitter();
            if (pFloatingSplitter->count() == 1)
            {
                insertWidgetIntoSplitter(pSplitter, pFloatingSplitter->widget(0), insertParam.append());
                updateSplitterHandles(pSplitter);
            }
            else if (pFloatingSplitter->orientation() == insertParam.orientation())
            {
                r_int32 nInsertIndex = insertParam.append() ? pSplitter->count() : 0;
                while (pFloatingSplitter->count())
                {
                    pSplitter->insertWidget(nInsertIndex++, pFloatingSplitter->widget(0));
                    updateSplitterHandles(pSplitter);
                }
            }
            else
            {
                insertWidgetIntoSplitter(pSplitter, pFloatingSplitter, insertParam.append());
            }

            m_pRootSplitter = pSplitter;
            addDockAreasToList(newDockContainers);

            // If we dropped the floating widget into the main dock container that does
            // not contain any dock widgets, then splitter is invisible and we need to
            // show it to display the docked widgets
            if (!pSplitter->isVisible())
            {
                pSplitter->show();
            }
            impl->dumpLayout();
        }

        void dropIntoAutoHideSideBar(CFloatingPanel* pFloatingWidget, EDockAreaState area)
        {
            ESideBarLocation location = toSideBarLocation(area);
            QList<CDockArea*> newDockContainers = pFloatingWidget->findChildren<CDockArea*>(QString(), Qt::FindChildrenRecursively);
            r_int32 nIndex = m_pDockManager->areaOverlay()->tabIndexUnderCursor();
            for (CDockArea* pDockArea : newDockContainers)
            {
                QList<IDockableWidget*> dockWidgets = pDockArea->dockWidgets();
                for (IDockableWidget* pDockWidget : dockWidgets)
                {
                    impl->createAutoHidePanel(location, pDockWidget, nIndex++);
                }
            }
        }

        void dropIntoCenterOfSection(CFloatingPanel* pFloatingWidget, CDockArea* pTargetContainer, r_int32 nIndex = 0)
        {
            IDockPanel* pFloatingPanel = pFloatingWidget->dockPanel();
            QList<IDockableWidget*> newDockWidgets = pFloatingPanel->dockWidgets();
            CDockArea* pTopLevelDockContainer = pFloatingPanel->topLevelDockArea();
            r_int32 nNewCurrentIndex = -1;
            nIndex = qMax(0, nIndex);

            // If the floating widget contains only one single dock are, then the
            // current dock widget of the dock area will also be the future current
            // dock widget in the drop area.
            if (pTopLevelDockContainer)
            {
                nNewCurrentIndex = pTopLevelDockContainer->currentIndex();
            }

            for (r_int32 i = 0; i < newDockWidgets.count(); ++i)
            {
                IDockableWidget* pDockWidget = newDockWidgets[i];
                pTargetContainer->insertDockWidget(nIndex + i, pDockWidget, false);
                // If the floating widget contains multiple bVisible dock areas, then we
                // simply pick the first bVisible open dock widget and make it
                // the current one.
                if (nNewCurrentIndex < 0 && !pDockWidget->isClosed())
                {
                    nNewCurrentIndex = i;
                }
            }
            pTargetContainer->slotSetCurrentIndex(nNewCurrentIndex + nIndex);
            pTargetContainer->updateTitleBarVisibility();
            return;
        }

        void dropIntoSection(CFloatingPanel* pFloatingWidget, CDockArea* pTargetContainer, EDockAreaState area, r_int32 nIndex = 0)
        {
            // Dropping into center means all dock widgets in the dropped floating
            // widget will become tabs of the drop area
            if (Area_Center == area)
            {
                dropIntoCenterOfSection(pFloatingWidget, pTargetContainer, nIndex);
                return;
            }

            IDockPanel* pFloatingPanel = pFloatingWidget->dockPanel();
            CDockInsertParam insertParam = dockAreaInsertParameters(area);
            QList<CDockArea*> newDockContainers = pFloatingPanel->findChildren<CDockArea*>(QString(), Qt::FindChildrenRecursively);
            QSplitter* pTargetAreaSplitter = findParent<QSplitter*>(pTargetContainer);

            if (!pTargetAreaSplitter)
            {
                QSplitter* pSplitter = newSplitter(insertParam.orientation());
                m_pLayout->replaceWidget(pTargetContainer, pSplitter);
                pSplitter->addWidget(pTargetContainer);
                updateSplitterHandles(pSplitter);
                pTargetAreaSplitter = pSplitter;
            }

            r_int32 nContainerIndex = pTargetAreaSplitter->indexOf(pTargetContainer);
            QSplitter* pFloatingSplitter = pFloatingPanel->rootSplitter();
            if (pTargetAreaSplitter->orientation() == insertParam.orientation())
            {
                QList<r_int32> sizes = pTargetAreaSplitter->sizes();
                r_int32 nTargetContainerSize = (insertParam.orientation() == Qt::Horizontal) ? pTargetContainer->width() : pTargetContainer->height();
                bool bAdjustSplitterSizes = true;
                if ((pFloatingSplitter->orientation() != insertParam.orientation()) && pFloatingSplitter->count() > 1)
                {
                    pTargetAreaSplitter->insertWidget(nContainerIndex + insertParam.insertOffset(), pFloatingSplitter);
                    updateSplitterHandles(pTargetAreaSplitter);
                }
                else
                {
                    bAdjustSplitterSizes = (pFloatingSplitter->count() == 1);
                    r_int32 nInsertIndex = nContainerIndex + insertParam.insertOffset();
                    while (pFloatingSplitter->count())
                    {
                        pTargetAreaSplitter->insertWidget(nInsertIndex++, pFloatingSplitter->widget(0));
                        updateSplitterHandles(pTargetAreaSplitter);
                    }
                }

                if (bAdjustSplitterSizes)
                {
                    r_int32 nSize = (nTargetContainerSize - pTargetAreaSplitter->handleWidth()) / 2;
                    sizes[nContainerIndex] = nSize;
                    sizes.insert(nContainerIndex, nSize);
                    pTargetAreaSplitter->setSizes(sizes);
                }
            }
            else
            {
                bool bAdjustSplitterSizes = true;
                QSplitter* pNewSplitter = newSplitter(insertParam.orientation());
                r_int32 nTargetContainerSize = (insertParam.orientation() == Qt::Horizontal) ? pTargetContainer->width() : pTargetContainer->height();
                if ((pFloatingSplitter->orientation() != insertParam.orientation()) && pFloatingSplitter->count() > 1)
                {
                    pNewSplitter->addWidget(pFloatingSplitter);
                    updateSplitterHandles(pNewSplitter);
                }
                else
                {
                    bAdjustSplitterSizes = (pFloatingSplitter->count() == 1);
                    while (pFloatingSplitter->count())
                    {
                        pNewSplitter->addWidget(pFloatingSplitter->widget(0));
                        updateSplitterHandles(pNewSplitter);
                    }
                }

                // Save the sizes before insertion and restore it later to prevent
                // shrinking of existing area
                QList<r_int32> sizes = pTargetAreaSplitter->sizes();
                insertWidgetIntoSplitter(pNewSplitter, pTargetContainer, !insertParam.append());
                updateSplitterHandles(pNewSplitter);
                if (bAdjustSplitterSizes)
                {
                    r_int32 nSize = nTargetContainerSize / 2;
                    pNewSplitter->setSizes({ nSize, nSize });
                }
                pTargetAreaSplitter->insertWidget(nContainerIndex, pNewSplitter);
                pTargetAreaSplitter->setSizes(sizes);
                updateSplitterHandles(pTargetAreaSplitter);
            }

            addDockAreasToList(newDockContainers);
            impl->dumpLayout();
        }

        void moveToNewSection(QWidget* pWidget, CDockArea* pTargetContainer, EDockAreaState area, r_int32 nIndex = 0)
        {
            // Dropping into center means all dock widgets in the dropped floating
            // widget will become tabs of the drop area
            if (Area_Center == area)
            {
                moveIntoCenterOfSection(pWidget, pTargetContainer, nIndex);
                return;
            }


            IDockableWidget* pDroppedDockWidget = qobject_cast<IDockableWidget*>(pWidget);
            CDockArea* pDroppedDockContainer = qobject_cast<CDockArea*>(pWidget);
            CDockArea* pNewDockContainer;
            if (pDroppedDockWidget)
            {
                pNewDockContainer = new CDockArea(m_pDockManager, impl);
                CDockArea* pOldDockContainer = pDroppedDockWidget->dockArea();
                if (pOldDockContainer)
                {
                    pOldDockContainer->removeDockWidget(pDroppedDockWidget);
                }
                pNewDockContainer->addDockWidget(pDroppedDockWidget);
            }
            else
            {
                pDroppedDockContainer->dockPanel()->removeDockArea(pDroppedDockContainer);
                pNewDockContainer = pDroppedDockContainer;
            }

            CDockInsertParam insertParam = dockAreaInsertParameters(area);
            QSplitter* pTargetAreaSplitter = findParent<QSplitter*>(pTargetContainer);
            r_int32 nContainerIndex = pTargetAreaSplitter->indexOf(pTargetContainer);
            QList<r_int32> sizes = pTargetAreaSplitter->sizes();
            if (pTargetAreaSplitter->orientation() == insertParam.orientation())
            {
                r_int32 nTargetContainerSize = (insertParam.orientation() == Qt::Horizontal) ? pTargetContainer->width() : pTargetContainer->height();
                pTargetAreaSplitter->insertWidget(nContainerIndex + insertParam.insertOffset(), pNewDockContainer);
                updateSplitterHandles(pTargetAreaSplitter);
                r_int32 nSize = (nTargetContainerSize - pTargetAreaSplitter->handleWidth()) / 2;
                sizes[nContainerIndex] = nSize;
                sizes.insert(nContainerIndex, nSize);
            }
            else
            {
                r_int32 nTargetContainerSize = (insertParam.orientation() == Qt::Horizontal) ? pTargetContainer->width() : pTargetContainer->height();
                QSplitter* pNewSplitter = newSplitter(insertParam.orientation());
                pNewSplitter->addWidget(pTargetContainer);
                insertWidgetIntoSplitter(pNewSplitter, pNewDockContainer, insertParam.append());
                updateSplitterHandles(pNewSplitter);
                r_int32 nSize = nTargetContainerSize / 2;
                pNewSplitter->setSizes({ nSize, nSize });
                pTargetAreaSplitter->insertWidget(nContainerIndex, pNewSplitter);
                updateSplitterHandles(pTargetAreaSplitter);
            }
            pTargetAreaSplitter->setSizes(sizes);

            addDockAreasToList({ pNewDockContainer });
        }

        void moveToContainer(QWidget* pWidget, EDockAreaState area)
        {
            IDockableWidget* pDroppedDockWidget = qobject_cast<IDockableWidget*>(pWidget);
            CDockArea* pDroppedDockContainer = qobject_cast<CDockArea*>(pWidget);
            CDockArea* pNewDockContainer;

            if (pDroppedDockWidget)
            {
                pNewDockContainer = new CDockArea(m_pDockManager, impl);
                CDockArea* pOldDockContainer = pDroppedDockWidget->dockArea();
                if (pOldDockContainer)
                {
                    pOldDockContainer->removeDockWidget(pDroppedDockWidget);
                }
                pNewDockContainer->addDockWidget(pDroppedDockWidget);
            }
            else
            {
                // We check, if we insert the dropped widget into the same place that
                // it already has and do nothing, if it is the same place. It would
                // also work without this check, but it looks nicer with the check
                // because there will be no layout updates
                CDockSplitter* pSplitter = findParent<CDockSplitter*>(pDroppedDockContainer);
                CDockInsertParam insertParam = dockAreaInsertParameters(area);
                if (pSplitter == m_pRootSplitter && insertParam.orientation() == pSplitter->orientation())
                {
                    if (insertParam.append() && pSplitter->lastWidget() == pDroppedDockContainer)
                    {
                        return;
                    }
                    else if (!insertParam.append() && pSplitter->firstWidget() == pDroppedDockContainer)
                    {
                        return;
                    }
                }
                pDroppedDockContainer->dockPanel()->removeDockArea(pDroppedDockContainer);
                pNewDockContainer = pDroppedDockContainer;
            }

            addDockArea(pNewDockContainer, area);
            m_lastAddedAreaCache[areaIdToIndex(area)] = pNewDockContainer;
        }

        void moveIntoCenterOfSection(QWidget* pWidget, CDockArea* pTargetContainer, r_int32 nIndex = 0)
        {
            IDockableWidget* pDroppedDockWidget = qobject_cast<IDockableWidget*>(pWidget);
            CDockArea* pDroppedContainer = qobject_cast<CDockArea*>(pWidget);

            nIndex = qMax(0, nIndex);
            if (pDroppedDockWidget)
            {
                CDockArea* pOldDockContainer = pDroppedDockWidget->dockArea();
                if (pOldDockContainer == pTargetContainer)
                {
                    return;
                }

                if (pOldDockContainer)
                {
                    pOldDockContainer->removeDockWidget(pDroppedDockWidget);
                }
                pTargetContainer->insertDockWidget(nIndex, pDroppedDockWidget, true);
            }
            else
            {
                QList<IDockableWidget*> newDockWidgets = pDroppedContainer->dockWidgets();
                r_int32 nNewCurrentIndex = pDroppedContainer->currentIndex();
                for (r_int32 i = 0; i < newDockWidgets.count(); ++i)
                {
                    IDockableWidget* pDockWidget = newDockWidgets[i];
                    pTargetContainer->insertDockWidget(nIndex + i, pDockWidget, false);
                }
                pTargetContainer->slotSetCurrentIndex(nIndex + nNewCurrentIndex);
                pDroppedContainer->dockPanel()->removeDockArea(pDroppedContainer);
                pDroppedContainer->deleteLater();
            }

            pTargetContainer->updateTitleBarVisibility();
            return;
        }

        void moveToAutoHideSideBar(QWidget* pWidget, EDockAreaState area, r_int32 nIndex = Tab_DefaultInsert)
        {
            IDockableWidget* pDroppedDockWidget = qobject_cast<IDockableWidget*>(pWidget);
            CDockArea* pDroppedDockContainer = qobject_cast<CDockArea*>(pWidget);
            ESideBarLocation location = toSideBarLocation(area);

            if (pDroppedDockWidget)
            {
                if (impl == pDroppedDockWidget->dockPanel())
                {
                    pDroppedDockWidget->slotSetAutoHide(true, location, nIndex);
                }
                else
                {
                    impl->createAutoHidePanel(location, pDroppedDockWidget, nIndex);
                }
            }
            else
            {
                if (impl == pDroppedDockContainer->dockPanel())
                {
                    pDroppedDockContainer->slotSetAutoHide(true, location, nIndex);
                }
                else
                {
                    for (IDockableWidget* pDockWidget : pDroppedDockContainer->openedDockWidgets())
                    {
                        if (!pDockWidget->features().testFlag(Feat_Pinnable))
                        {
                            continue;
                        }

                        impl->createAutoHidePanel(location, pDockWidget, nIndex++);
                    }
                }
            }
        }

        void addDockAreasToList(const QList<CDockArea*> newDockContainers)
        {
            r_int32 nCountBefore = m_dockContainers.count();
            r_int32 nNewContainerCount = newDockContainers.count();
            appendDockAreas(newDockContainers);
            // If the user dropped a floating widget that contains only one single
            // bVisible dock area, then its title bar button Btn_Undock is
            // likely hidden. We need to ensure, that it is bVisible
            for (CDockArea* pDockArea : newDockContainers)
            {
                pDockArea->titleBarButton(Btn_Close)->setVisible(true);
                pDockArea->titleBarButton(Btn_AutoHide)->setVisible(true);
            }

            // We need to ensure, that the dock area title bar is bVisible. The title bar
            // is invisible, if the dock are is a single dock area in a floating widget.
            if (1 == nCountBefore)
            {
                m_dockContainers.at(0)->updateTitleBarVisibility();
            }

            if (1 == nNewContainerCount)
            {
                m_dockContainers.last()->updateTitleBarVisibility();
            }

            emitDockAreasAdded();
        }

        void appendDockAreas(const QList<CDockArea*> newDockContainers)
        {
            m_dockContainers.append(newDockContainers);
            for (CDockArea* pDockArea : newDockContainers)
            {
                QObject::connect(pDockArea,
                    &CDockArea::sigViewToggled,
                    impl,
                    std::bind(&IDockPanelPrivate::onDockAreaViewToggled, this, std::placeholders::_1));
            }
        }

        void saveChildNodesState(QXmlStreamWriter& stream, QWidget* pWidget)
        {
            QSplitter* pSplitter = qobject_cast<QSplitter*>(pWidget);
            if (pSplitter)
            {
                stream.writeStartElement("pSplitter");
                stream.writeAttribute("orientation", (pSplitter->orientation() == Qt::Horizontal) ? "|" : "-");
                stream.writeAttribute("Count", QString::number(pSplitter->count()));
                TK_PRINT("NodeSplitter orient: " << pSplitter->orientation() << " WidgetCont: " << pSplitter->count());
                for (r_int32 i = 0; i < pSplitter->count(); ++i)
                {
                    saveChildNodesState(stream, pSplitter->widget(i));
                }

                stream.writeStartElement("sizes");
                for (r_int32 nSize : pSplitter->sizes())
                {
                    stream.writeCharacters(QString::number(nSize) + " ");
                }
                stream.writeEndElement();
                stream.writeEndElement();
            }
            else
            {
                CDockArea* m_pDockArea = qobject_cast<CDockArea*>(pWidget);
                if (m_pDockArea)
                {
                    m_pDockArea->saveState(stream);
                }
            }
        }

        void saveAutoHideWidgetsState(QXmlStreamWriter& stream)
        {
            for (const CAutoHideSideBar* pSideTabBar : m_sideTabBarWidgets.values())
            {
                if (!pSideTabBar->count())
                {
                    continue;
                }

                pSideTabBar->saveState(stream);
            }
        }

        bool restoreChildNodes(CDockingStateReader& stream, QWidget*& pCreatedWidget, bool bTesting)
        {
            bool bResult = true;
            while (stream.readNextStartElement())
            {
                if (stream.name() == QLatin1String("pSplitter"))
                {
                    bResult = restoreSplitter(stream, pCreatedWidget, bTesting);
                    TK_PRINT("pSplitter");
                }
                else if (stream.name() == QLatin1String("Area"))
                {
                    bResult = restoreDockArea(stream, pCreatedWidget, bTesting);
                    TK_PRINT("pDockArea");
                }
                else if (stream.name() == QLatin1String("pSideBar"))
                {
                    bResult = restoreSideBar(stream, pCreatedWidget, bTesting);
                    TK_PRINT("pSideBar");
                }
                else
                {
                    stream.skipCurrentElement();
                    TK_PRINT("Unknown element");
                }
            }

            return bResult;
        }

        bool restoreSplitter(CDockingStateReader& stream, QWidget*& pCreatedWidget, bool bTesting)
        {
            bool bOk;
            QString qsOrientation = stream.attributes().value("orientation").toString();

            // Check if the orientation string is right
            if (!qsOrientation.startsWith("|") && !qsOrientation.startsWith("-"))
            {
                return false;
            }

            // The "|" shall indicate a vertical splitter handle which in turn means
            // a Horizontal orientation of the splitter layout.
            bool bHorizontalSplitter = qsOrientation.startsWith("|");
            // In version 0 we had a small bug. The "|" indicated a vertical orientation,
            // but this is wrong, because only the splitter handle is vertical, the
            // layout of the splitter is a horizontal layout. We fix this here
            if (stream.fileVersion() == 0)
            {
                bHorizontalSplitter = !bHorizontalSplitter;
            }

            r_int32 nOrientation = bHorizontalSplitter ? Qt::Horizontal : Qt::Vertical;
            r_int32 nWidgetCount = stream.attributes().value("Count").toInt(&bOk);
            if (!bOk)
            {
                return false;
            }
            TK_PRINT("Restore NodeSplitter m_orientation: " << nOrientation << " nWidgetCount: " << nWidgetCount);
            QSplitter* pSplitter = nullptr;
            if (!bTesting)
            {
                pSplitter = newSplitter(static_cast<Qt::Orientation>(nOrientation));
            }

            bool bVisible = false;
            QList<r_int32> sizes;
            while (stream.readNextStartElement())
            {
                bool bResult = true;
                QWidget* pChildNode = nullptr;
                if (stream.name() == QLatin1String("pSplitter"))
                {
                    bResult = restoreSplitter(stream, pChildNode, bTesting);
                }
                else if (stream.name() == QLatin1String("Area"))
                {
                    bResult = restoreDockArea(stream, pChildNode, bTesting);
                }
                else if (stream.name() == QLatin1String("sizes"))
                {
                    QString qsSizes = stream.readElementText().trimmed();
                    TK_PRINT("sizes: " << qsSizes);
                    QTextStream textStream(&qsSizes);
                    while (!textStream.atEnd())
                    {
                        r_int32 nValue;
                        textStream >> nValue;
                        sizes.append(nValue);
                    }
                }
                else
                {
                    stream.skipCurrentElement();
                }

                if (!bResult)
                {
                    return false;
                }

                if (bTesting || !pChildNode)
                {
                    continue;
                }

                TK_PRINT("pChildNode isVisible " << pChildNode->isVisible() << " isVisibleTo " << pChildNode->isVisibleTo(pSplitter));
                pSplitter->addWidget(pChildNode);
                bVisible |= pChildNode->isVisibleTo(pSplitter);
            }

            if (!bTesting)
            {
                updateSplitterHandles(pSplitter);
            }

            if (sizes.count() != nWidgetCount)
            {
                return false;
            }

            if (!bTesting)
            {
                if (!pSplitter->count())
                {
                    tku::safeDeletePtr(pSplitter);
                }
                else
                {
                    pSplitter->setSizes(sizes);
                    pSplitter->setVisible(bVisible);
                }
                pCreatedWidget = pSplitter;
            }
            else
            {
                pCreatedWidget = nullptr;
            }
            return true;
        }

        bool restoreDockArea(CDockingStateReader& stream, QWidget*& pCreatedWidget, bool bTesting)
        {
            CDockArea* pDockArea = nullptr;
            bool bResult = CDockArea::restoreState(stream, pDockArea, bTesting, impl);
            if (bResult && pDockArea)
            {
                appendDockAreas({ pDockArea });
            }
            pCreatedWidget = pDockArea;
            return bResult;
        }

        bool restoreSideBar(CDockingStateReader& stream, QWidget*& pCreatedWidget, bool bTesting)
        {
            Q_UNUSED(pCreatedWidget)
                // Simply ignore side bar auto hide widgets from saved state if
                // auto hide support is disabled
                if (!CDockConfig::testAutoHideFlag(AutoHide_Enabled))
                {
                    return true;
                }

            bool bOk;
            ESideBarLocation eLocation = (ESideBarLocation)stream.attributes().value("Area").toInt(&bOk);
            if (!bOk)
            {
                return false;
            }

            while (stream.readNextStartElement())
            {
                if (stream.name() != QLatin1String("pWidget"))
                {
                    continue;
                }

                QStringView name = stream.attributes().value("Name");
                if (name.isEmpty())
                {
                    return false;
                }

                bool bOk;
                bool bClosed = stream.attributes().value("bClosed").toInt(&bOk);
                if (!bOk)
                {
                    return false;
                }

                r_int32 nSize = stream.attributes().value("nSize").toInt(&bOk);
                if (!bOk)
                {
                    return false;
                }

                stream.skipCurrentElement();
                IDockableWidget* pDockWidget = m_pDockManager->findDockWidget(name.toString());
                if (!pDockWidget || bTesting)
                {
                    continue;
                }

                CAutoHideSideBar* pSideBar = impl->autoHideSideBar(eLocation);
                CAutoHidePanel* pAutoHidePanel;
                if (pDockWidget->isAutoHide())
                {
                    pAutoHidePanel = pDockWidget->autoHidePanel();
                    if (pAutoHidePanel->autoHideSideBar() != pSideBar)
                    {
                        pSideBar->addAutoHideWidget(pAutoHidePanel);
                    }
                }
                else
                {
                    pAutoHidePanel = pSideBar->insertDockWidget(-1, pDockWidget);
                }
                pAutoHidePanel->setSize(nSize);
                pDockWidget->setProperty(ClosedProperty, bClosed);
                pDockWidget->setProperty(DirtyProperty, false);
            }

            return true;
        }

        void dumpRecursive(r_int32 nLevel, QWidget* pWidget)
        {
#if defined(QT_DEBUG)
            QSplitter* pSplitter = qobject_cast<QSplitter*>(pWidget);
            QByteArray buf;
            buf.fill(' ', nLevel * 4);
            if (pSplitter)
            {
#ifdef ADS_DEBUG_PRINT
                qDebug("%sSplitter %stream v: %stream c: %stream",
                    (const char*)buf,
                    (pSplitter->orientation() == Qt::Vertical) ? "--" : "|",
                    pSplitter->isHidden() ? " " : "v",
                    QString::number(pSplitter->count()).toStdString().c_str());
                std::cout << (const char*)buf << "pSplitter "
                    << ((pSplitter->orientation() == Qt::Vertical) ? "--" : "|") << " "
                    << (pSplitter->isHidden() ? " " : "v") << " "
                    << QString::number(pSplitter->count()).toStdString() << std::endl;
#endif
                for (r_int32 i = 0; i < pSplitter->count(); ++i)
                {
                    dumpRecursive(nLevel + 1, pSplitter->widget(i));
                }
            }
            else
            {
                CDockArea* pDockArea = qobject_cast<CDockArea*>(pWidget);
                if (!pDockArea)
                {
                    return;
                }
#ifdef ADS_DEBUG_PRINT
                qDebug("%sDockArea", (const char*)buf);
                std::cout << (const char*)buf
                    << (pDockArea->isHidden() ? " " : "v")
                    << (pDockArea->openDockWidgetsCount() > 0 ? " " : "c")
                    << " pDockArea " << "[hs: " << pDockArea->sizePolicy().horizontalStretch() << ", vs: " << pDockArea->sizePolicy().verticalStretch() << "]" << std::endl;
                buf.fill(' ', (nLevel + 1) * 4);
                for (r_int32 i = 0; i < pDockArea->dockWidgetsCount(); ++i)
                {
                    std::cout << (const char*)buf << (i == pDockArea->currentIndex() ? "*" : " ");
                    IDockableWidget* pDockWidget = pDockArea->dockWidget(i);
                    std::cout << (pDockWidget->isHidden() ? " " : "v");
                    std::cout << (pDockWidget->isClosed() ? "c" : " ") << " ";
                    std::cout << pDockWidget->windowTitle().toStdString() << std::endl;
                }
#endif
            }
#else
            Q_UNUSED(nLevel);
            Q_UNUSED(pWidget);
#endif
        }

        eDropMode getDropMode(const QPoint& ptTarget)
        {
            CDockArea* pDockArea = impl->dockAreaAt(ptTarget);
            EDockAreaState dropArea = Area_Default;
            EDockAreaState containerDropArea = m_pDockManager->areaOverlay()->dropAreaUnderCursor();

            if (pDockArea)
            {
                CDockOverlay* pDropOverlay = m_pDockManager->dockAreaOverlay();
                pDropOverlay->setAllowedAreas(pDockArea->allowedAreas());
                dropArea = pDropOverlay->showOverlay(pDockArea);
                if (containerDropArea != Area_Default &&
                    containerDropArea != dropArea)
                {
                    dropArea = Area_Default;
                }

                if (dropArea != Area_Default)
                {
                    TK_PRINT("Dock Area Drop Content: " << dropArea);
                    return DropModeIntoArea;
                }
            }

            // mouse is over container
            if (Area_Default == dropArea)
            {
                dropArea = containerDropArea;
                TK_PRINT("pPanel Drop Content: " << dropArea);
                if (dropArea != Area_Default)
                {
                    return DropModeIntoContainer;
                }
            }

            return DropModeInvalid;
        }

        void initVisibleDockAreaCount()
        {
            if (m_nVisibleDockAreaCount > -1)
            {
                return;
            }

            m_nVisibleDockAreaCount = 0;
            for (CDockArea* pDockArea : m_dockContainers)
            {
                m_nVisibleDockAreaCount += pDockArea->isHidden() ? 0 : 1;
            }
        }

        r_int32& visibleDockAreaCount()
        {
            // Lazy initialisation - we initialize the m_nVisibleDockAreaCount variable
            // on first use
            initVisibleDockAreaCount();
            return m_nVisibleDockAreaCount;
        }

        void onVisibleDockAreaCountChanged()
        {
            CDockArea* pTopLevelDockContainer = impl->topLevelDockArea();
            if (pTopLevelDockContainer)
            {
                this->m_pTopLevelDockContainer = pTopLevelDockContainer;
                pTopLevelDockContainer->updateTitleBarButtonVisibility(true);
            }
            else if (this->m_pTopLevelDockContainer)
            {
                this->m_pTopLevelDockContainer->updateTitleBarButtonVisibility(false);
                this->m_pTopLevelDockContainer = nullptr;
            }
        }

        void emitDockAreasRemoved()
        {
            onVisibleDockAreaCountChanged();
            Q_EMIT impl->sigDockAreasRemoved();
        }

        void emitDockAreasAdded()
        {
            onVisibleDockAreaCountChanged();
            Q_EMIT impl->sigDockAreasAdded();
        }

        CDockSplitter* newSplitter(Qt::Orientation orientation, QWidget* parent = nullptr)
        {
            CDockSplitter* pSplitter = new CDockSplitter(orientation, parent);
            pSplitter->setOpaqueResize(CDockConfig::testAttribute(Attr_OpaqueSplitter));
            pSplitter->setChildrenCollapsible(false);
            return pSplitter;
        }

        void adjustSplitterSizesOnInsertion(QSplitter* pSplitter, qreal lastRatio = 1.0)
        {
            r_int32 nAreaSize = (pSplitter->orientation() == Qt::Horizontal) ? pSplitter->width() : pSplitter->height();
            QList<r_int32> splitterSizes = pSplitter->sizes();

            qreal totRatio = splitterSizes.size() - 1.0 + lastRatio;
            for (r_int32 i = 0; i < splitterSizes.size() - 1; i++)
            {
                splitterSizes[i] = nAreaSize / totRatio;
            }
            splitterSizes.back() = nAreaSize * lastRatio / totRatio;
            pSplitter->setSizes(splitterSizes);
        }

        void updateSplitterHandles(QSplitter* pSplitter)
        {
            if (!m_pDockManager->centralWidget() || !pSplitter)
            {
                return;
            }

            for (r_int32 i = 0; i < pSplitter->count(); ++i)
            {
                pSplitter->setStretchFactor(i, widgetResizesWithContainer(pSplitter->widget(i)) ? 1 : 0);
            }
        }

        bool widgetResizesWithContainer(QWidget* widget)
        {
            if (!m_pDockManager->centralWidget())
            {
                return true;
            }

            CDockArea* pDockArea = qobject_cast<CDockArea*>(widget);
            if (pDockArea)
            {
                return pDockArea->isCentralWidgetArea();
            }

            CDockSplitter* pInnerSplitter = qobject_cast<CDockSplitter*>(widget);
            if (pInnerSplitter)
            {
                return pInnerSplitter->isResizingWithContainer();
            }
            return false;
        }

        void onDockAreaViewToggled(bool bVisible)
        {
            CDockArea* pDockArea = qobject_cast<CDockArea*>(impl->sender());
            m_nVisibleDockAreaCount += bVisible ? 1 : -1;
            onVisibleDockAreaCountChanged();
            Q_EMIT impl->sigDockAreaViewToggled(pDockArea, bVisible);
        }

        IDockPanel*                              impl;
        r_int32                                      m_nVisibleDockAreaCount;
        bool                                     m_bFloating;
        bool                                     m_bDelayedAutoHideShow;
        r_uint32                             m_nzOrderIndex;
        QTimer                                   m_delayedAutoHideTimer;
        QGridLayout*                             m_pLayout;
        CAutoHideTab*                            m_pDelayedAutoHideTab;
        CDockSplitter*                           m_pRootSplitter;
        CDockArea*                          m_lastAddedAreaCache[5];
        CDockArea*                          m_pTopLevelDockContainer;
        QList<CDockArea*>                   m_dockContainers;
        QPointer<IDockManager>                 m_pDockManager;
        QList<CAutoHidePanel*>           m_autoHideContainers;
        QMap<ESideBarLocation, CAutoHideSideBar*> m_sideTabBarWidgets;
    }; // class IDockPanelPrivate


    /************************************************************************/
    /* class IDockPanel                                                     */
    /************************************************************************/
    IDockPanel::IDockPanel(IDockManager* pDockManager, QWidget* parent)
        : Super(parent)
    {
        impl = boost::make_shared<IDockPanelPrivate>(this);
        impl->m_pDockManager = pDockManager;
        impl->m_bFloating = floatingWidget() != nullptr;

        impl->m_pLayout = new QGridLayout();
        impl->m_pLayout->setContentsMargins(0, 0, 0, 0);
        impl->m_pLayout->setSpacing(0);
        impl->m_pLayout->setColumnStretch(1, 1);
        impl->m_pLayout->setRowStretch(1, 1);
        setLayout(impl->m_pLayout);

        // The function impl->newSplitter() accesses the config flags from dock
        // manager which in turn requires a properly constructed dock manager.
        // If this dock container is the dock manager, then it is not properly
        // constructed yet because this base class constructor is called before
        // the constructor of the IDockManager private class
        if (pDockManager != this)
        {
            impl->m_pDockManager->registerDockContainer(this);
            createRootSplitter();
            createSideTabBarWidgets();
        }
    }

    IDockPanel::~IDockPanel()
    {
        if (impl->m_pDockManager)
        {
            impl->m_pDockManager->removeDockContainer(this);
        }
    }

    CDockArea* IDockPanel::addDockWidget(EDockAreaState area, IDockableWidget* pDockwidget, CDockArea* pDockArea, r_int32 nIndex)
    {
        IDockableWidget* pTopLevelDockWidget = topLevelDockWidget();
        CDockArea* pOldDockContainer = pDockwidget->dockArea();
        if (pOldDockContainer)
        {
            pOldDockContainer->removeDockWidget(pDockwidget);
        }

        pDockwidget->setDockManager(impl->m_pDockManager);
        CDockArea* pRetDockContainer = nullptr;
        if (pDockArea)
        {
            pRetDockContainer = impl->addDockWidgetToDockArea(area, pDockwidget, pDockArea, nIndex);
        }
        else
        {
            pRetDockContainer = impl->addDockWidgetToArea(area, pDockwidget);
        }

        if (pTopLevelDockWidget)
        {
            IDockableWidget* pNewTopLevelDockWidget = topLevelDockWidget();
            // If the container contained only one bVisible dock widget, the we need
            // to emit a top nLevel event for this widget because it is not the one and
            // only bVisible docked widget anymore
            if (!pNewTopLevelDockWidget)
            {
                IDockableWidget::emitTopLevelEventForWidget(pTopLevelDockWidget, false);
            }
        }
        return pRetDockContainer;
    }

    CAutoHidePanel* IDockPanel::createAutoHidePanel(ESideBarLocation area, IDockableWidget* pDockWidget, r_int32 nIndex)
    {
        if (!CDockConfig::testAutoHideFlag(AutoHide_Enabled))
        {
            Q_ASSERT_X(false, "IDockPanel::createAndInitializeDockWidgetOverlayContainer",
                "Requested area does not exist in config");
            return nullptr;
        }
        if (impl->m_pDockManager != pDockWidget->dockManager())
        {
            pDockWidget->setDockManager(impl->m_pDockManager); // Auto hide Dock pPanel needs a valid dock manager
        }

        return autoHideSideBar(area)->insertDockWidget(nIndex, pDockWidget);
    }

    void IDockPanel::removeDockWidget(IDockableWidget* pDockWidget)
    {
        CDockArea* pDockArea = pDockWidget->dockArea();
        if (pDockArea)
        {
            pDockArea->removeDockWidget(pDockWidget);
        }
    }

    r_uint32 IDockPanel::zOrderIndex() const
    {
        return impl->m_nzOrderIndex;
    }

    bool IDockPanel::isInFrontOf(IDockPanel* pOther) const
    {
        return zOrderIndex() > pOther->zOrderIndex();
    }

    bool IDockPanel::event(QEvent* e)
    {
        bool bResult = QWidget::event(e);
        if (e->type() == QEvent::WindowActivate)
        {
            impl->m_nzOrderIndex = ++zOrderCounter;
        }
        else if (e->type() == QEvent::Show && !impl->m_nzOrderIndex)
        {
            impl->m_nzOrderIndex = ++zOrderCounter;
        }

        return bResult;
    }

    QList<CAutoHidePanel*> IDockPanel::autoHideWidgets() const
    {
        return impl->m_autoHideContainers;
    }

    void IDockPanel::addDockArea(CDockArea* pDockArea, EDockAreaState area)
    {
        IDockPanel* pPanel = pDockArea->dockPanel();
        if (pPanel && pPanel != this)
        {
            pPanel->removeDockArea(pDockArea);
        }

        impl->addDockArea(pDockArea, area);
    }

    void IDockPanel::removeDockArea(CDockArea* pDockArea)
    {
        TK_PRINT("IDockPanel::removeDockArea");
        // If it is an auto hide area, then there is nothing much to do
        if (pDockArea->isAutoHide())
        {
            pDockArea->setAutoHidePanel(nullptr);
            return;
        }

        pDockArea->disconnect(this);
        impl->m_dockContainers.removeAll(pDockArea);
        CDockSplitter* pSplitter = findParent<CDockSplitter*>(pDockArea);

        // Remove are from parent splitter and recursively hide tree of parent
        // splitters if it has no bVisible content
        pDockArea->setParent(nullptr);
        hideEmptyParentSplitters(pSplitter);

        // Remove this area from cached areas
        CDockArea** iter = std::find(std::begin(impl->m_lastAddedAreaCache), std::end(impl->m_lastAddedAreaCache), pDockArea);
        if (iter != std::end(impl->m_lastAddedAreaCache))
        {
            *iter = nullptr;
        }

        // If splitter has more than 1 widgets, we are finished and can leave
        if (pSplitter->count() > 1)
        {
            goto emitAndExit;
        }

        // If this is the m_pRootSplitter we need to remove empty splitters to
        // avoid too many empty splitters
        if (pSplitter == impl->m_pRootSplitter)
        {
            TK_PRINT("Removed from m_pRootSplitter");
            // If splitter is empty, we are finished
            if (!pSplitter->count())
            {
                pSplitter->hide();
                goto emitAndExit;
            }

            QWidget* widget = pSplitter->widget(0);
            CDockSplitter* pChildSplitter = qobject_cast<CDockSplitter*>(widget);
            // If the one and only content widget of the splitter is not a splitter
            // then we are finished
            if (!pChildSplitter)
            {
                goto emitAndExit;
            }

            // We replace the superfluous m_pRootSplitter with the pChildSplitter
            pChildSplitter->setParent(nullptr);
            QLayoutItem* pItem = impl->m_pLayout->replaceWidget(pSplitter, pChildSplitter);
            impl->m_pRootSplitter = pChildSplitter;
            tku::safeDeletePtr(pItem);
        }
        else if (pSplitter->count() == 1)
        {
            QSplitter* pParentSplitter = findParent<QSplitter*>(pSplitter);
            QList<r_int32> sizes = pParentSplitter->sizes();
            QWidget* pWidget = pSplitter->widget(0);
            pWidget->setParent(this);
            replaceSplitterWidget(pParentSplitter, pSplitter, pWidget);
            pParentSplitter->setSizes(sizes);
        }

        tku::safeDeletePtr(pSplitter);

    emitAndExit:
        updateSplitterHandles(pSplitter);
        IDockableWidget* pTopLevelWidget = topLevelDockWidget();

        // Updated the title bar visibility of the dock widget if there is only
        // one single bVisible dock widget
        IDockableWidget::emitTopLevelEventForWidget(pTopLevelWidget, true);
        dumpLayout();
        impl->emitDockAreasRemoved();
    }

    CDockArea* IDockPanel::dockAreaAt(const QPoint& ptGlobal) const
    {
        for (CDockArea* const & m_pDockArea : impl->m_dockContainers)
        {
            if (m_pDockArea->isVisible() && m_pDockArea->rect().contains(m_pDockArea->mapFromGlobal(ptGlobal)))
            {
                return m_pDockArea;
            }
        }

        return nullptr;
    }

    CDockArea* IDockPanel::dockArea(r_int32 nIndex) const
    {
        return (nIndex < dockAreaCount()) ? impl->m_dockContainers[nIndex] : nullptr;
    }

    bool IDockPanel::isFloating() const
    {
        return impl->m_bFloating;
    }

    r_int32 IDockPanel::dockAreaCount() const
    {
        return impl->m_dockContainers.count();
    }

    r_int32 IDockPanel::visibleDockAreaCount() const
    {
        r_int32 bResult = 0;
        for (CDockArea* pDockArea : impl->m_dockContainers)
        {
            if (pDockArea)
            {
                bResult += pDockArea->isHidden() ? 0 : 1;
            }
        }

        return bResult;

        // TODO Cache or precalculate this to speed it up because it is used during
        // movement of floating widget
        //return impl->visibleDockAreaCount();
    }


    //============================================================================
    void IDockPanel::dropFloatingWidget(CFloatingPanel* pFloatingWidget, const QPoint& ptTarget)
    {
        IDockableWidget* pSingleDroppedDockWidget = pFloatingWidget->topLevelDockWidget();
        IDockableWidget* pingleDockWidget = topLevelDockWidget();
        EDockAreaState dropArea = Area_Default;
        EDockAreaState containerDropArea = impl->m_pDockManager->areaOverlay()->dropAreaUnderCursor();
        bool bDropped = false;

        CDockArea* pDockArea = dockAreaAt(ptTarget);
        // mouse is over dock area
        if (pDockArea)
        {
            CDockOverlay* pDropOverlay = impl->m_pDockManager->dockAreaOverlay();
            pDropOverlay->setAllowedAreas(pDockArea->allowedAreas());
            dropArea = pDropOverlay->showOverlay(pDockArea);
            if (containerDropArea != Area_Default &&
                containerDropArea != dropArea)
            {
                dropArea = Area_Default;
            }

            if (dropArea != Area_Default)
            {
                TK_PRINT("Dock Area Drop Content: " << dropArea);
                r_int32 nIndex = impl->m_pDockManager->dockAreaOverlay()->tabIndexUnderCursor();
                impl->dropIntoSection(pFloatingWidget, pDockArea, dropArea, nIndex);
                bDropped = true;
            }
        }

        // mouse is over container or auto hide side bar
        if (Area_Default == dropArea && Area_Default != containerDropArea)
        {
            if (isSideBarArea(containerDropArea))
            {
                TK_PRINT("pPanel Drop Content: " << containerDropArea);
                impl->dropIntoAutoHideSideBar(pFloatingWidget, containerDropArea);
            }
            else
            {
                TK_PRINT("pPanel Drop Content: " << containerDropArea);
                impl->dropIntoContainer(pFloatingWidget, containerDropArea);
            }
            bDropped = true;
        }

        // Remove the auto hide widgets from the pFloatingWidget and insert
        // them into this widget
        for (CAutoHidePanel* pAutohideConatiner : pFloatingWidget->dockPanel()->autoHideWidgets())
        {
            if (pAutohideConatiner)
            {
                CAutoHideSideBar* pSideBar = autoHideSideBar(pAutohideConatiner->sideBarLocation());
                pSideBar->addAutoHideWidget(pAutohideConatiner);
            }
        }

        if (bDropped)
        {
            // Fix https://github.com/githubuser0xFFFF/Qt-Advanced-Docking-System/issues/351
            pFloatingWidget->hideAndDeleteLater();

            // If we dropped a floating widget with only one single dock widget, then we
            // drop a top nLevel widget that changes from floating to docked now
            IDockableWidget::emitTopLevelEventForWidget(pSingleDroppedDockWidget, false);

            // If there was a top nLevel widget before the drop, then it is not top
            // nLevel widget anymore
            IDockableWidget::emitTopLevelEventForWidget(pingleDockWidget, false);
        }

        window()->activateWindow();
        if (pSingleDroppedDockWidget)
        {
            impl->m_pDockManager->notifyWidgetOrAreaRelocation(pSingleDroppedDockWidget);
        }
        impl->m_pDockManager->notifyFloatingWidgetDrop(pFloatingWidget);
    }

    void IDockPanel::dropWidget(QWidget* pWidget, EDockAreaState eDropArea, CDockArea* pTargetContainer, r_int32 nIndex)
    {
        IDockableWidget* pTopDockWidget = topLevelDockWidget();
        if (pTargetContainer)
        {
            impl->moveToNewSection(pWidget, pTargetContainer, eDropArea, nIndex);
        }
        else if (isSideBarArea(eDropArea))
        {
            impl->moveToAutoHideSideBar(pWidget, eDropArea, nIndex);
        }
        else
        {
            impl->moveToContainer(pWidget, eDropArea);
        }

        // If there was a top nLevel widget before the drop, then it is not top
        // nLevel widget anymore
        IDockableWidget::emitTopLevelEventForWidget(pTopDockWidget, false);

        window()->activateWindow();
        impl->m_pDockManager->notifyWidgetOrAreaRelocation(pWidget);
    }

    QList<CDockArea*> IDockPanel::openedDockAreas() const
    {
        QList<CDockArea*> results;
        for (CDockArea* pDockArea : impl->m_dockContainers)
        {
            if (pDockArea && !pDockArea->isHidden())
            {
                results.append(pDockArea);
            }
        }

        return results;
    }

    QList<IDockableWidget*> IDockPanel::openedDockWidgets() const
    {
        QList<IDockableWidget*> results;
        for (CDockArea* pDockArea : impl->m_dockContainers)
        {
            if (pDockArea && !pDockArea->isHidden())
            {
                results.append(pDockArea->openedDockWidgets());
            }
        }

        return results;
    }

    bool IDockPanel::hasOpenDockAreas() const
    {
        for (CDockArea* pDockArea : impl->m_dockContainers)
        {
            if (pDockArea && !pDockArea->isHidden())
            {
                return true;
            }
        }

        return false;
    }

    void IDockPanel::saveState(QXmlStreamWriter& stream) const
    {
        TK_PRINT("IDockPanel::saveState isFloating "
            << isFloating());

        stream.writeStartElement("pPanel");
        stream.writeAttribute("bFloating", QString::number(isFloating() ? 1 : 0));
        if (isFloating())
        {
            CFloatingPanel* pFloatingWidget = floatingWidget();
            QByteArray geometry = pFloatingWidget->saveGeometry();
#if QT_VERSION < 0x050900
            stream.writeTextElement("Geometry", qByteArrayToHex(geometry, ' '));
#else
            stream.writeTextElement("Geometry", geometry.toHex(' '));
#endif
        }
        impl->saveChildNodesState(stream, impl->m_pRootSplitter);
        impl->saveAutoHideWidgetsState(stream);
        stream.writeEndElement();
    }


    bool IDockPanel::restoreState(CDockingStateReader& stream, bool bTesting)
    {
        bool bFloating = stream.attributes().value("bFloating").toInt();
        TK_PRINT("Restore IDockPanel bFloating" << bFloating);

        QWidget* newRootSplitter{};
        if (!bTesting)
        {
            impl->m_nVisibleDockAreaCount = -1;// invalidate the dock area count
            impl->m_dockContainers.clear();
            std::fill(std::begin(impl->m_lastAddedAreaCache), std::end(impl->m_lastAddedAreaCache), nullptr);
        }

        if (bFloating)
        {
            if (!stream.readNextStartElement() || stream.name() != QLatin1String("Geometry"))
            {
                return false;
            }

            QByteArray geometryString = stream.readElementText(CDockingStateReader::ErrorOnUnexpectedElement).toLocal8Bit();
            QByteArray geometry = QByteArray::fromHex(geometryString);
            if (geometry.isEmpty())
            {
                return false;
            }

            if (!bTesting)
            {
                CFloatingPanel* pFloatingWidget = floatingWidget();
                if (pFloatingWidget)
                {
                    pFloatingWidget->restoreGeometry(geometry);
                }
            }
        }

        if (!impl->restoreChildNodes(stream, newRootSplitter, bTesting))
        {
            return false;
        }

        if (bTesting)
        {
            return true;
        }

        // If the root splitter is empty, rostoreChildNodes returns a 0 pointer
        // and we need to create a new empty root splitter
        if (!newRootSplitter)
        {
            newRootSplitter = impl->newSplitter(Qt::Horizontal);
        }

        impl->m_pLayout->replaceWidget(impl->m_pRootSplitter, newRootSplitter);
        CDockSplitter* pOldRoot = impl->m_pRootSplitter;
        impl->m_pRootSplitter = qobject_cast<CDockSplitter*>(newRootSplitter);
        pOldRoot->deleteLater();

        return true;
    }

    QSplitter* IDockPanel::rootSplitter() const
    {
        return impl->m_pRootSplitter;
    }

    void IDockPanel::createRootSplitter()
    {
        if (impl->m_pRootSplitter)
        {
            return;
        }
        impl->m_pRootSplitter = impl->newSplitter(Qt::Horizontal);
        impl->m_pLayout->addWidget(impl->m_pRootSplitter, 1, 1); // Add it to the center - the 0 and 2 indexes are used for the SideTabBar widgets
    }

    void IDockPanel::createSideTabBarWidgets()
    {
        if (!CDockConfig::testAutoHideFlag(AutoHide_Enabled))
        {
            return;
        }

        {
            ESideBarLocation location = ESideBarLocation::SB_Left;
            impl->m_sideTabBarWidgets[location] = new CAutoHideSideBar(this, location);
            impl->m_pLayout->addWidget(impl->m_sideTabBarWidgets[location], 1, 0);
        }

        {
            ESideBarLocation location = ESideBarLocation::SB_Right;
            impl->m_sideTabBarWidgets[location] = new CAutoHideSideBar(this, location);
            impl->m_pLayout->addWidget(impl->m_sideTabBarWidgets[location], 1, 2);
        }

        {
            ESideBarLocation location = ESideBarLocation::SB_Bottom;
            impl->m_sideTabBarWidgets[location] = new CAutoHideSideBar(this, location);
            impl->m_pLayout->addWidget(impl->m_sideTabBarWidgets[location], 2, 1);
        }

        {
            ESideBarLocation location = ESideBarLocation::SB_Top;
            impl->m_sideTabBarWidgets[location] = new CAutoHideSideBar(this, location);
            impl->m_pLayout->addWidget(impl->m_sideTabBarWidgets[location], 0, 1);
        }
    }

    void IDockPanel::dumpLayout()
    {
#if (ADS_DEBUG_LEVEL > 0)
        qDebug("\n\nDumping layout --------------------------");
        std::cout << "\n\nDumping layout --------------------------" << std::endl;
        impl->dumpRecursive(0, impl->m_pRootSplitter);
        qDebug("--------------------------\n\n");
        std::cout << "--------------------------\n\n" << std::endl;
#endif
    }

    CDockArea* IDockPanel::lastAddedDockAreaWidget(EDockAreaState area) const
    {
        return impl->m_lastAddedAreaCache[areaIdToIndex(area)];
    }

    bool IDockPanel::hasTopLevelDockWidget() const
    {
        QList<CDockArea*> dockContainers = openedDockAreas();
        if (dockContainers.count() != 1)
        {
            return false;
        }

        return dockContainers[0]->openDockWidgetsCount() == 1;
    }

    IDockableWidget* IDockPanel::topLevelDockWidget() const
    {
        CDockArea* pTopLevelDockContainer = topLevelDockArea();
        if (!pTopLevelDockContainer)
        {
            return nullptr;
        }

        QList<IDockableWidget*> dockWidgets = pTopLevelDockContainer->openedDockWidgets();
        if (dockWidgets.count() != 1)
        {
            return nullptr;
        }

        return dockWidgets[0];
    }

    CDockArea* IDockPanel::topLevelDockArea() const
    {
        QList<CDockArea*> dockContainers = openedDockAreas();
        if (dockContainers.count() != 1)
        {
            return nullptr;
        }

        return dockContainers[0];
    }

    QList<IDockableWidget*> IDockPanel::dockWidgets() const
    {
        QList<IDockableWidget*> results;
        for (const CDockArea* pDockArea : impl->m_dockContainers)
        {
            if (pDockArea)
            {
                results.append(pDockArea->dockWidgets());
            }
        }

        return results;
    }

    void IDockPanel::updateSplitterHandles(QSplitter* pSplitter)
    {
        impl->updateSplitterHandles(pSplitter);
    }

    void IDockPanel::registerAutoHideWidget(CAutoHidePanel* pAutohideContainer)
    {
        impl->m_autoHideContainers.append(pAutohideContainer);
        Q_EMIT sigAutoHideWidgetCreated(pAutohideContainer);
        TK_PRINT("impl->m_autoHideContainers.count() " << impl->m_autoHideContainers.count());
    }

    void IDockPanel::removeAutoHideWidget(CAutoHidePanel* pAutohideContainer)
    {
        impl->m_autoHideContainers.removeAll(pAutohideContainer);
    }

    EDockFeatures IDockPanel::features() const
    {
        EDockFeatures features(Feat_All);
        for (const CDockArea* pDockArea : impl->m_dockContainers)
        {
            if (pDockArea)
            {
                features &= pDockArea->features();
            }
        }

        return features;
    }

    CFloatingPanel* IDockPanel::floatingWidget() const
    {
        return findParent<CFloatingPanel*>(this);
    }

    void IDockPanel::closeOtherAreas(CDockArea* pKeepOpenContainer)
    {
        for (CDockArea* pDockArea : impl->m_dockContainers)
        {
            if (pDockArea == pKeepOpenContainer)
            {
                continue;
            }

            if (!pDockArea->features(OP_And).testFlag(Feat_Closable))
            {
                continue;
            }

            // We do not close areas with widgets with custom close handling
            if (pDockArea->features(OP_Or).testFlag(Feat_CustomClose))
            {
                continue;
            }

            pDockArea->slotCloseArea();
        }
    }

    CAutoHideSideBar* IDockPanel::autoHideSideBar(ESideBarLocation area) const
    {
        return impl->m_sideTabBarWidgets[area];
    }

    QRect IDockPanel::contentRect() const
    {
        if (!impl->m_pRootSplitter)
        {
            return QRect();
        }

        if (impl->m_pRootSplitter->hasVisibleContent())
        {
            return impl->m_pRootSplitter->geometry();
        }
        else
        {
            QRect rtContent = this->rect();
            rtContent.adjust(
                autoHideSideBar(SB_Left)->sizeHint().width(),
                autoHideSideBar(SB_Top)->sizeHint().height(),
                -autoHideSideBar(SB_Right)->sizeHint().width(),
                -autoHideSideBar(SB_Bottom)->sizeHint().height());

            return rtContent;
        }
    }

    QRect IDockPanel::contentRectGlobal() const
    {
        if (!impl->m_pRootSplitter)
        {
            return QRect();
        }
        return globalGeometry(impl->m_pRootSplitter);
    }

    IDockManager* IDockPanel::dockManager() const
    {
        return impl->m_pDockManager;
    }

    void IDockPanel::handleAutoHideWidgetEvent(QEvent* e, QWidget* w)
    {
        if (!CDockConfig::testAutoHideFlag(AutoHide_MouseOver))
        {
            return;
        }

        if (dockManager()->isRestoringState())
        {
            return;
        }

        CAutoHideTab* pAutoHideTab = qobject_cast<CAutoHideTab*>(w);
        if (pAutoHideTab)
        {
            switch (e->type())
            {
            case QEvent::Enter:
                {
                    if (!pAutoHideTab->dockWidget()->isVisible())
                    {
                        impl->m_pDelayedAutoHideTab = pAutoHideTab;
                        impl->m_bDelayedAutoHideShow = true;
                        impl->m_delayedAutoHideTimer.start();
                    }
                    else
                    {
                        impl->m_delayedAutoHideTimer.stop();
                    }
                }
                break;

            case QEvent::MouseButtonPress:
                impl->m_delayedAutoHideTimer.stop();
                break;

            case QEvent::Leave:
                {
                    if (pAutoHideTab->dockWidget()->isVisible())
                    {
                        impl->m_pDelayedAutoHideTab = pAutoHideTab;
                        impl->m_bDelayedAutoHideShow = false;
                        impl->m_delayedAutoHideTimer.start();
                    }
                    else
                    {
                        impl->m_delayedAutoHideTimer.stop();
                    }
                }
                break;

            default:
                break;
            }
            return;
        }

        CAutoHidePanel* pAutoHidePanel = qobject_cast<CAutoHidePanel*>(w);
        if (pAutoHidePanel)
        {
            switch (e->type())
            {
            case QEvent::Enter:
            case QEvent::Hide:
                impl->m_delayedAutoHideTimer.stop();
                break;

            case QEvent::Leave:
                {
                    if (pAutoHidePanel->isVisible())
                    {
                        impl->m_pDelayedAutoHideTab = pAutoHidePanel->autoHideTab();
                        impl->m_bDelayedAutoHideShow = false;
                        impl->m_delayedAutoHideTimer.start();
                    }
                }
                break;

            default:
                break;
            }
            return;
            return;
        }
    }
} // namespace tkb
// EOF IDockPanel.cpp
