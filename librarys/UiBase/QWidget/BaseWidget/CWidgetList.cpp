#include "CWidgetList.h"
#include <UiResource/CThemeManager.h>

namespace tkb
{
    /************************************************************************/
    /* class CWidgetList                                                    */
    /************************************************************************/
    CWidgetList::CWidgetList(Qt::Orientation ott, QWidget* parent/* = nullptr*/)
        : CWidget("tk_widgetlist", parent)
        , m_orientation(ott)
        , m_marginInfo(6, 6, 6, 6)
        , m_nSpacing(6)
        , m_bHasEdging(false)
    {

    }

    CWidgetList::CWidgetList(Qt::Orientation ott, const char* const qsImageFileName, r_int32 nXSplit1, r_int32 nXSplit2, r_int32 nYSplit1, r_int32 nYSplit2, QWidget* parent/* = nullptr*/)
        : CWidget("tk_widgetlist", parent)
        , m_orientation(ott)
        , m_marginInfo(4, 4, 4, 4)
        , m_nSpacing(4)
        , m_bHasEdging(false)
    {

    }

    CWidgetList::~CWidgetList()
    {
        //tkb::safeClearContainer(&m_vItems);
    }

    Qt::Orientation CWidgetList::orientation() const
    {
        return m_orientation;
    }

    void CWidgetList::setOrientation(Qt::Orientation ott)
    {
        m_orientation = ott;
    }

    r_int32 CWidgetList::count() const
    {
        return m_vItems.size();
    }

    void CWidgetList::clear()
    {
        for (const CWidgetItem* pItem: m_vItems)
        {
            if (nullptr != pItem && nullptr != pItem->m_pWidget)
            {
                pItem->m_pWidget->hide();
            }
        }
        tku::safeClearContainer(m_vItems);
    }

    QSize CWidgetList::minimumSizeHint() const
    {
        return getSize(true);
    }

    QSize CWidgetList::getSize(bool bWidgetVisible) const
    {
        r_int32 nWidth = 0;
        r_int32 nHeight = 0;
        r_int32 nWidgetCount = 0;
        for (const CWidgetItem* pItem : m_vItems)
        {
            bool bWidgetVisible = true;
            if (bWidgetVisible)
            {
                bWidgetVisible = (nullptr == pItem->m_pWidget || pItem->m_bVisible);
            }

            if (nullptr != pItem && bWidgetVisible)
            {
                if (pItem->isFixedSize())
                {
                    if (Qt::Horizontal == m_orientation)
                    {
                        nWidth += pItem->m_nFixedLength;
                        if (nullptr != pItem->m_pWidget)
                        {
                            nHeight = qMax<r_int32>(nHeight, pItem->m_pWidget->height());
                        }
                    }
                    else if (Qt::Vertical == m_orientation)
                    {
                        nHeight += pItem->m_nFixedLength;
                        if (nullptr != pItem->m_pWidget)
                        {
                            nWidth = qMax<r_int32>(nWidth, pItem->m_pWidget->width());
                        }
                    }
                }
                nWidgetCount++;
            }
        }

        if (Qt::Horizontal == m_orientation && nWidgetCount > 0)
        {
            nWidth += (nWidgetCount * m_nSpacing);
        }
        else if (Qt::Vertical == m_orientation && nWidgetCount > 0)
        {
            nHeight += (nWidgetCount * m_nSpacing);
        }

        nWidth += (m_marginInfo.left() + m_marginInfo.right());
        nHeight += (m_marginInfo.top() + m_marginInfo.bottom());

        return QSize(nWidth, nHeight);
    }

    void CWidgetList::setSpacing(r_int32 nSpacing)
    {
        m_nSpacing = nSpacing;
        resetLayout(size());
    }

    void CWidgetList::setMargin(r_int32 nLeftMargin, r_int32 nTopMargin, r_int32 nRightMargin, r_int32 nBottomMargin)
    {
        m_marginInfo.m_nLeft = nLeftMargin;
        m_marginInfo.m_nTop = nTopMargin;
        m_marginInfo.m_nRight = nRightMargin;
        m_marginInfo.m_nBottom = nBottomMargin;
        resetLayout(size());
    }

    r_int32 CWidgetList::getSpacing() const
    {
        return m_nSpacing;
    }

    CSpaceInfo CWidgetList::getMargin() const
    {
        return m_marginInfo;
    }

    r_int32 CWidgetList::addFixedWidget(QWidget* pWidget, EWidgetAnchor anchor /*= WAC_MIDDLE*/, bool bForceVisible /*= false*/)
    {
        return insertFixedWidget(m_vItems.size(), pWidget, anchor, bForceVisible);
    }

    r_int32 CWidgetList::insertFixedWidget(r_int32 idx, QWidget* pWidget, EWidgetAnchor anchor /*= WAC_MIDDLE*/, bool bForceVisible /*= false*/)
    {
        if (nullptr != pWidget)
        {
            setChild(pWidget);

            CWidgetItem* pItem = new CWidgetItem();
            if (nullptr != pItem)
            {
                pItem->m_pWidget = pWidget;
                pItem->m_perpAnchor = anchor;
                pItem->m_nFixedLength = (Qt::Horizontal == m_orientation ? pWidget->width() : pWidget->height());
                if (bForceVisible)
                {
                    pWidget->setVisible(true);
                    pItem->m_bVisible = true;
                }
                else
                {
                    pItem->m_bVisible = pWidget->isVisible();
                }
                m_vItems.insert(idx, pItem);
                resetLayout(size());
            }
            pWidget->installEventFilter(this);
        }
        return idx;
    }

    void CWidgetList::addFixedSpace(r_int32 nFixedSpace)
    {
        CWidgetItem* pItem = new CWidgetItem();
        if (nullptr != pItem)
        {
            pItem->m_nFixedLength = nFixedSpace;
            m_vItems.push_back(pItem);
            resetLayout(size());
        }
    }

    r_int32 CWidgetList::addStretchWidget(QWidget* pWidget, r_int32 nStretchFactor, EWidgetAnchor anchor /*= WAC_MIDDLE*/, bool bForceVisible /*= false*/)
    {
        return insertStretchWidget(m_vItems.size(), pWidget, nStretchFactor, anchor, bForceVisible);
    }

    r_int32 CWidgetList::insertStretchWidget(r_int32 idx, QWidget* pWidget, r_int32 nStretchFactor, EWidgetAnchor anchor /*= WAC_MIDDLE*/, bool bForceVisible /*= false*/)
    {
        if (nullptr != pWidget)
        {
            setChild(pWidget);
            CWidgetItem* pItem = new CWidgetItem();
            if (nullptr != pItem)
            {
                pItem->m_pWidget = pWidget;
                pItem->m_perpAnchor = anchor;
                pItem->m_nStretchFactor = nStretchFactor;
                if (bForceVisible)
                {
                    pWidget->setVisible(true);
                    pItem->m_bVisible = true;
                }
                else
                {
                    pItem->m_bVisible = pWidget->isVisible();
                }
                m_vItems.insert(idx, pItem);
                resetLayout(size());
            }
            pWidget->installEventFilter(this);
        }
        return idx;
    }

    void CWidgetList::addStretchSpace(r_int32 nStretchFactor)
    {
        CWidgetItem* pItem = new CWidgetItem();
        if (nullptr != pItem)
        {
            pItem->m_nStretchFactor = nStretchFactor;
            m_vItems.push_back(pItem);
            resetLayout(size());
        }
    }

    void CWidgetList::changeStretch(QWidget* pWidget, r_int32 nStretchFactor)
    {
        for (CWidgetItem* pItem : m_vItems)
        {
            if (nullptr != pItem && pWidget == pItem->m_pWidget)
            {
                pItem->m_nOldStretchFactor = pItem->m_nStretchFactor;
                pItem->m_nStretchFactor = nStretchFactor;
                break;
            }
        }
    }

    void CWidgetList::resetOldStretch(QWidget* pWidget)
    {
        for (CWidgetItem* pItem : m_vItems)
        {
            if (nullptr != pItem && pWidget == pItem->m_pWidget)
            {
                pItem->m_nStretchFactor = pItem->m_nOldStretchFactor;
                break;
            }
        }
        resetLayout(size());
    }

    void CWidgetList::updateWidgetLength()
    {
        for (CWidgetItem* pItem : m_vItems)
        {
            if (nullptr != pItem
                && nullptr != pItem->m_pWidget
                && pItem->isFixedSize())
            {
                if (Qt::Horizontal == m_orientation)
                {
                    pItem->m_nFixedLength = pItem->m_pWidget->width();
                }
                else if (Qt::Vertical == m_orientation)
                {
                    pItem->m_nFixedLength = pItem->m_pWidget->height();
                }
            }
        }
        resetLayout(size());
    }

    void CWidgetList::updateWidgetLength(const QWidget* pWidget)
    {
        for (CWidgetItem* pItem : m_vItems)
        {
            if (nullptr != pItem
                && nullptr != pItem->m_pWidget
                && pWidget == pItem->m_pWidget
                && pItem->isFixedSize())
            {
                if (Qt::Horizontal == m_orientation)
                {
                    pItem->m_nFixedLength = pWidget->width();
                }
                else if (Qt::Vertical == m_orientation)
                {
                    pItem->m_nFixedLength = pWidget->height();
                }
                resetLayout(size());
                break;
            }
        }
    }

    void CWidgetList::updateWidgetLengthRecursively()
    {
        for (const CWidgetItem* pItem : m_vItems)
        {
            if (nullptr == pItem || nullptr == pItem->m_pWidget)
            {
                continue;
            }

            CWidgetList* pSubList = dynamic_cast<CWidgetList*>(pItem->m_pWidget);
            if (nullptr != pSubList)
            {
                pSubList->updateWidgetLengthRecursively();
            }
        }
        updateWidgetLength();
    }

    const CWidgetList::CWidgetItem* CWidgetList::getItem(r_int32 nIndex) const
    {
        if (nIndex >= 0 && nIndex < m_vItems.size())
        {
            return m_vItems[nIndex];
        }
        return nullptr;
    }

    const CWidgetList::CWidgetItem* CWidgetList::getItembyWidget(QWidget* pWidget) const
    {
        for (const CWidgetItem* pItem : m_vItems)
        {
            if (nullptr != pItem && pWidget == pItem->m_pWidget)
            {
                return pItem;
            }
        }
        return nullptr;
    }

    QWidget* CWidgetList::widgetAt(r_int32 nIndex)
    {
        if (nIndex >= 0 && nIndex < m_vItems.size())
        {
            return m_vItems[nIndex]->m_pWidget;
        }
        return nullptr;
    }

    const QWidget* CWidgetList::widgetAtConst(r_int32 nIndex) const
    {
        if (nIndex >= 0 && nIndex < m_vItems.size())
        {
            return m_vItems[nIndex]->m_pWidget;
        }
        return nullptr;
    }

    QWidget* CWidgetList::popWidgetAt(r_int32 nIndex)
    {
        if (nIndex >= 0 && nIndex < m_vItems.size())
        {
            if (nullptr == m_vItems[nIndex])
            {
                return nullptr;
            }

            QWidget* pWidget = m_vItems[nIndex]->m_pWidget;
            m_vItems.remove(nIndex);
            resetLayout(size());
            return pWidget;
        }
        return nullptr;
    }

    QVector<QWidget*> CWidgetList::popAll()
    {
        QVector<QWidget*> vec;
        for (r_int32 nIndex = m_vItems.size() - 1; nIndex >= 0; nIndex--)
        {
            if (nullptr == m_vItems[nIndex])
            {
                vec.prepend(nullptr);
                m_vItems.remove(nIndex);
                continue;
            }

            QWidget* pWidget = m_vItems[nIndex]->m_pWidget;
            vec.prepend(pWidget);
            m_vItems.remove(nIndex);
        }
        resetLayout(size());
        return vec;
    }

    r_int32 CWidgetList::removeWidget(QWidget* pWidget)
    {
        for (r_int32 nIndex = 0; nIndex < m_vItems.size(); ++nIndex)
        {
            if (nullptr == m_vItems[nIndex])
            {
                continue;
            }

            if (pWidget == m_vItems[nIndex]->m_pWidget)
            {
                removeWidgetAt(nIndex);
                return nIndex;
            }
        }
        return -1;
    }

    r_int32 CWidgetList::setWidgetVisible(QWidget* pWidget, bool bVisible)
    {
        if (nullptr != pWidget)
        {
            for (r_int32 i = 0; i < m_vItems.size(); ++i)
            {
                if (nullptr != m_vItems[i]
                    && pWidget == m_vItems[i]->m_pWidget)
                {
                    m_vItems[i]->m_bVisible = bVisible;
                    m_vItems[i]->m_pWidget->setVisible(bVisible);
                    return i;
                }
            }
        }
        return -1;
    }

    void CWidgetList::removeWidgetAt(r_int32 nIndex)
    {
        if (nIndex >= 0
            && nIndex < m_vItems.size()
            && nullptr != m_vItems[nIndex]
            && nullptr != m_vItems[nIndex]->m_pWidget)
        {
            m_vItems[nIndex]->m_pWidget->hide();
            m_vItems.remove(nIndex);
            resetLayout(size());
        }
    }

    void CWidgetList::removeAllWidgets()
    {
        for (r_int32 nIndex = 0; nIndex < m_vItems.size(); ++nIndex)
        {
            if (nullptr != m_vItems[nIndex]
                && nullptr != m_vItems[nIndex]->m_pWidget)
            {
                m_vItems[nIndex]->m_pWidget->setVisible(false);
            }
        }
        m_vItems.clear();
        resetLayout(size());
    }

    void CWidgetList::reset()
    {
        resetLayout(size());
    }

    void CWidgetList::updateList()
    {
        QSize sz = getSize(false);
        if (Qt::Horizontal == m_orientation)
        {
            resize(sz.width(), height());
        }
        else if (Qt::Vertical == m_orientation)
        {
            resize(width(), sz.height());
        }
    }

    void CWidgetList::adjustListSize()
    {
        QSize sz = minimumSizeHint();
        if (Qt::Horizontal == m_orientation)
        {
            resize(sz.width(), height());
        }
        else if (Qt::Vertical == m_orientation)
        {
            resize(width(), sz.height());
        }
    }

    bool CWidgetList::contains(const QWidget* pWidget)
    {
        for (const CWidgetItem* pItem : m_vItems)
        {
            if (nullptr != pItem
                && pWidget == pItem->m_pWidget)
            {
                return true;
            }
        }
        return false;
    }

    void CWidgetList::paintEvent(QPaintEvent* e)
    {
        CWidget::paintEvent(e);

        QPainter painter(this);
        //drawBackground(&painter, rect());

        if (m_bHasEdging)
        {
            QPen pen = painter.pen();
            painter.setPen(QPen(TK_CLR(CLR_BasicBase), 2, Qt::SolidLine));
            painter.drawRect(rect());
            painter.setPen(pen);
        }
    }

    void CWidgetList::resizeEvent(QResizeEvent* e)
    {
        CWidget::resizeEvent(e);

        resetLayout(e->size());
    }

    bool CWidgetList::eventFilter(QObject* pObj, QEvent* e)
    {
        if (QEvent::Hide == e->type())
        {
            for (CWidgetItem* pWidget : m_vItems)
            {
                if (nullptr != pWidget && pObj == pWidget->m_pWidget)
                {
                    pWidget->m_bVisible = false;
                    resetLayout(size());
                    return false;
                }
            }
        }
        else if (QEvent::Show == e->type())
        {
            for (CWidgetItem* pWidget : m_vItems)
            {
                if (nullptr != pWidget
                    && pObj == pWidget->m_pWidget)
                {
                    pWidget->m_bVisible = true;
                    resetLayout(size());
                    return false;
                }
            }
        }
        return false;
    }

    bool CWidgetList::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        switch (nEventID)
        {
        /*case EVT_WIDGETLIST_UPDATE:
            {
                updateWidgetLength();
            }
            return true;*/

        default:
            return CWidget::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
        }
    }

    void CWidgetList::resetLengths()
    {
        for (CWidgetItem* pWidget : m_vItems)
        {
            if (nullptr != pWidget
                && nullptr != pWidget->m_pWidget
                && pWidget->isFixedSize())
            {
                pWidget->m_nFixedLength = (Qt::Horizontal == m_orientation) ? pWidget->m_pWidget->width() : pWidget->m_pWidget->height();
            }
        }
    }

    void CWidgetList::resetLayout(QSize size)
    {
        r_int32 nItemTotal = 0;
        r_int32 nFixedSizeTotal = 0;
        r_int32 nStretchFactorTotal = 0;
        for (const CWidgetItem* pWidget : m_vItems)
        {
            if (nullptr != pWidget && pWidget->m_bVisible)
            {
                nItemTotal += 1;
                if (pWidget->isFixedSize())
                {
                    nFixedSizeTotal += pWidget->m_nFixedLength;
                }
                else
                {
                    nStretchFactorTotal += pWidget->m_nStretchFactor;
                }
            }
        }

        r_int32 nChangableSizeTotal = (Qt::Horizontal == m_orientation)
            ? (size.width() - m_marginInfo.left() - m_marginInfo.right() - nFixedSizeTotal - m_nSpacing * (nItemTotal - 1))
            : (size.height() - m_marginInfo.top() - m_marginInfo.bottom() - nFixedSizeTotal - m_nSpacing * (nItemTotal - 1));

        if (Qt::Horizontal == m_orientation)
        {
            r_int32 nLeft = m_marginInfo.left();
            r_int32 nInnerHeight = size.height() - m_marginInfo.top() - m_marginInfo.bottom();
            for ( const CWidgetItem* pWidget : m_vItems)
            {
                if (nullptr != pWidget && pWidget->m_bVisible)
                {
                    if (pWidget->isFixedSize())
                    {
                        if (nullptr != pWidget->m_pWidget)
                        {
                            if (WAC_FILL == pWidget->m_perpAnchor)
                            {
                                pWidget->m_pWidget->setGeometry(nLeft, m_marginInfo.top(), pWidget->m_nFixedLength, nInnerHeight);
                            }
                            else
                            {
                                r_int32 nY = m_marginInfo.top() + (nInnerHeight - pWidget->m_pWidget->height()) / 2;    // WAC_MIDDLE
                                if (WAC_MIDDLE != pWidget->m_perpAnchor)
                                {
                                    nY = (WAC_FORWARD == pWidget->m_perpAnchor) ? m_marginInfo.top() : (size.height() - m_marginInfo.bottom() - pWidget->m_pWidget->height());
                                }
                                pWidget->m_pWidget->move(nLeft, nY);
                            }
                        }
                        nLeft += (pWidget->m_nFixedLength + m_nSpacing);
                    }
                    else
                    {
                        r_int32 nWidth = nChangableSizeTotal * pWidget->m_nStretchFactor / nStretchFactorTotal;
                        if (nullptr != pWidget->m_pWidget)
                        {
                            nWidth = qMax<r_int32>(nWidth, pWidget->m_pWidget->minimumWidth());
                            r_int32 nY = m_marginInfo.top();
                            r_int32 nHeight = nInnerHeight;
                            if (WAC_FILL != pWidget->m_perpAnchor)
                            {
                                nHeight = pWidget->m_pWidget->height();
                                nY = m_marginInfo.top() + (nInnerHeight - pWidget->m_pWidget->height()) / 2;    // WAC_MIDDLE
                                if (WAC_MIDDLE != pWidget->m_perpAnchor)
                                {
                                    nY = (WAC_FORWARD == pWidget->m_perpAnchor) ? m_marginInfo.top() : (size.height() - m_marginInfo.bottom() - pWidget->m_pWidget->height());
                                }
                            }
                            pWidget->m_pWidget->setGeometry(nLeft, nY, nWidth, nHeight);
                        }
                        nLeft += (nWidth + m_nSpacing);
                        nChangableSizeTotal -= nWidth;
                        nStretchFactorTotal -= pWidget->m_nStretchFactor;
                    }
                }
            }
        }
        else
        {
            r_int32 nTop = m_marginInfo.top();
            r_int32 nInnerWidth = size.width() - m_marginInfo.left() - m_marginInfo.right();
            for (const CWidgetItem* pWidget : m_vItems)
            {
                if (nullptr != pWidget && pWidget->m_bVisible)
                {
                    if (pWidget->isFixedSize())
                    {
                        if (nullptr != pWidget->m_pWidget)
                        {
                            if (WAC_FILL == pWidget->m_perpAnchor)
                            {
                                pWidget->m_pWidget->setGeometry(m_marginInfo.left(), nTop, nInnerWidth, pWidget->m_nFixedLength);
                            }
                            else
                            {
                                r_int32 nX = m_marginInfo.left() + (nInnerWidth - pWidget->m_pWidget->width()) / 2;     // WAC_MIDDLE
                                if (WAC_MIDDLE != pWidget->m_perpAnchor)
                                {
                                    nX = (WAC_FORWARD == pWidget->m_perpAnchor) ? m_marginInfo.left() : (size.width() - m_marginInfo.right() - pWidget->m_pWidget->width());
                                }
                                pWidget->m_pWidget->move(nX, nTop);
                            }
                        }
                        nTop += (pWidget->m_nFixedLength + m_nSpacing);
                    }
                    else
                    {
                        r_int32 nHeight = nChangableSizeTotal * pWidget->m_nStretchFactor / nStretchFactorTotal;
                        if (nullptr != pWidget->m_pWidget)
                        {
                            nHeight = qMax<r_int32>(nHeight, pWidget->m_pWidget->minimumHeight());
                            r_int32 nX = m_marginInfo.left();
                            r_int32 nWidth = nInnerWidth;
                            if (WAC_FILL != pWidget->m_perpAnchor)
                            {
                                nWidth = pWidget->m_pWidget->width();
                                nX = m_marginInfo.left() + (nInnerWidth - pWidget->m_pWidget->width()) / 2;     // WAC_MIDDLE
                                if (WAC_MIDDLE != pWidget->m_perpAnchor)
                                {
                                    nX = (WAC_FORWARD == pWidget->m_perpAnchor) ? m_marginInfo.left() : (size.width() - m_marginInfo.right() - pWidget->m_pWidget->width());
                                }
                            }
                            pWidget->m_pWidget->setGeometry(nX, nTop, nWidth, nHeight);
                        }
                        nTop += (nHeight + m_nSpacing);
                        nChangableSizeTotal -= nHeight;
                        nStretchFactorTotal -= pWidget->m_nStretchFactor;
                    }
                }
            }
        }
    }

}