#include "CHpfTableBody.h"
#include "CHpfTable.h"
#include "CHpfTableBodyColumn.h"
#include "Delegate/IBaseTableDelegate.h"
#include <QDebug>

namespace tkb
{
    /************************************************************************/
    /* class CHpfTableBody                                                  */
    /************************************************************************/
    CHpfTableBody::CHpfTableBody(r_int32 nTableID, CHpfTable* pTable, QWidget* parent/* = nullptr*/)
        : IBaseTableBody(nTableID)
        , m_pTable(pTable)
        , m_qTModel(nullptr)
        , m_nShiftStartRowIndex(-1)
        , m_nHoverRowIndex(-1)
    {
        setFocusPolicy(Qt::StrongFocus);
        setMouseTracking(true);

        m_pNumberColumn = new CHpfTableBodyColumn(TABLE_NUMBER_COL_ID, this, this);
        m_pPlaceholderColumn = new CHpfTableBodyColumn(TABLE_PLACEHOLDER_COL_ID, this, this);
    }

    CHpfTableBody::~CHpfTableBody()
    {

    }

    r_int32 CHpfTableBody::vOffset() const
    {
        return TK_GETFUNC(m_pTable, vOffset, 0);
    }

    bool CHpfTableBody::hasFlag(ETableFlag flag) const
    {
        return TK_GETFUNC(m_pTable, hasFlag, false, flag);
    }

    void CHpfTableBody::uflagChanged(ETableFlags flags)
    {
        TK_CALLFUNC(m_pNumberColumn, setVisible, flags & TF_SHOW_NUMBER);
        TK_CALLFUNC(m_pPlaceholderColumn, setVisible, flags & TF_SHOW_PLACEHOLDER);
    }

    void CHpfTableBody::moveColumn(r_int32 idx, r_int32 nX, r_int32 nWidth)
    {
        CHpfTableBodyColumn* pColumn = getColumnByIndex(idx);
        TK_CALLFUNC(pColumn, setGeometry, nX, 0, nWidth, height());
        pColumn->setVisible(nWidth > 0);  // 宽度为0时隐藏, 避免无效绘制
    }

    r_int32 CHpfTableBody::getWidth(r_int32 idx) const
    {
        CHpfTableBodyColumn* pColumn = getColumnByIndex(idx);
        if (pColumn)
            return pColumn->getAdaptiveWidth(true);  // 估算模式: CJK=2/ASCII=1 视觉宽度, 只测最宽字符串
        return 0;
    }

    r_int32 CHpfTableBody::rowTotalHeight() const
    {
        return TK_GETFUNC(m_qTModel, rowTotalHeight, 0);
    }

    CHpfTableBodyColumn* CHpfTableBody::getColumnByIndex(r_int32 idx) const
    {
        if (TABLE_NUMBER_COL_ID == idx)
        {
            return m_pNumberColumn;
        }
        else if (TABLE_PLACEHOLDER_COL_ID == idx)
        {
            return m_pPlaceholderColumn;
        }
        else if (m_columns.size() > idx)
        {
            return m_columns[idx];
        }
        return nullptr;
    }

    /************************************************************************/
    /* selection / hover（原 BodyModel 逻辑）                               */
    /************************************************************************/
    r_int32 CHpfTableBody::rowStartIndex() const
    {
        return vOffset() / rowHeightWithLine();
    }

    r_int32 CHpfTableBody::rowEndIndex(bool bRender, r_int32 nVisibleHeight /*= 0*/) const
    {
        r_int32 nVOffset = vOffset();
        r_int32 nRowHeight = rowHeightWithLine();
        r_int32 nRowTotalHeight = rowTotalHeight();
        if (bRender && nRowTotalHeight <= nVisibleHeight)
        {
            r_int32 nRenderRow = (nVisibleHeight + nVOffset - nRowTotalHeight + nRowHeight - 1) / nRowHeight;
            return rowCount() - 1 + nRenderRow;
        }
        return rowCount() - 1 - (nRowTotalHeight - nVisibleHeight - nVOffset) / nRowHeight;
    }

    r_int32 CHpfTableBody::yToRowIndex(r_int32 y) const
    {
        TK_NULL(m_qTModel, -1);
        return (y + vOffset() - m_qTModel->borderWidth()) / m_qTModel->rowHeightWithLine();
    }

    r_int32 CHpfTableBody::selectedRowFirst() const
    {
        return m_selectedRowIndexs.empty() ? -1 : *m_selectedRowIndexs.begin();
    }

    bool CHpfTableBody::isRowSelected(r_int32 nRowIndex) const
    {
        return m_selectedRowIndexs.end() != m_selectedRowIndexs.find(nRowIndex);
    }

    void CHpfTableBody::selectRowByCtrl(r_int32 nRowIndex)
    {
        m_nShiftStartRowIndex = nRowIndex;
        set<r_int32>::iterator it = m_selectedRowIndexs.find(nRowIndex);
        if (m_selectedRowIndexs.end() != it)
            m_selectedRowIndexs.erase(it);
        else
            m_selectedRowIndexs.insert(nRowIndex);
    }

    void CHpfTableBody::selectRowByShiftEnd(r_int32 nRowIndex)
    {
        if (m_nShiftStartRowIndex >= 0)
        {
            r_int32 nAddStart = qMin<r_int32>(m_nShiftStartRowIndex, nRowIndex);
            r_int32 nAddEnd = qMax<r_int32>(m_nShiftStartRowIndex, nRowIndex);
            for (r_int32 nIndex = nAddStart; nIndex <= nAddEnd; ++nIndex)
            {
                m_selectedRowIndexs.insert(nIndex);
            }
        }
    }

    void CHpfTableBody::setSelectedRow(r_int32 nRowIndex)
    {
        m_nShiftStartRowIndex = nRowIndex;
        m_selectedRowIndexs.clear();
        m_selectedRowIndexs.insert(nRowIndex);
    }

    /************************************************************************/
    /* 事件处理                                                              */
    /************************************************************************/
    void CHpfTableBody::keyPressEvent(QKeyEvent* e)
    {
        CWidget::keyPressEvent(e);

        TK_NULL(e);
        TK_NULL(m_qTModel);

        switch (e->key())
        {
        case Qt::Key_Delete:
            break;
        case Qt::Key_Up:
        case Qt::Key_Down:
            handleKeyUpDown(e);
            break;
        case Qt::Key_Home:
            selectRowByIndex(0, e->modifiers(), e->type());
            break;
        case Qt::Key_End:
            selectRowByIndex(rowCount() - 1, e->modifiers(), e->type());
            break;
        case Qt::Key_PageUp:
            {
                if (hasFlag(TF_TOP_ROW_COMPLETE))
                {
                    r_int32 nMinValue = vOffset() - height();
                    nMinValue = max(nMinValue, 0);
                    deliverEvent(EVT_SCROLLBAR_SET_VALUE, Qt::Vertical, nMinValue);
                }
                else
                {
                    r_int32 nSelectedRow = selectedRowFirst();
                    selectRowByIndex(max(0, nSelectedRow - rowCountPerView()), e->modifiers(), e->type());
                }
            }
            break;
        case Qt::Key_PageDown:
            {
                if (hasFlag(TF_TOP_ROW_COMPLETE))
                {
                    r_int32 nMaxValue = vOffset() + height();
                    nMaxValue = min(nMaxValue, rowTotalHeight());
                    deliverEvent(EVT_SCROLLBAR_SET_VALUE, Qt::Vertical, nMaxValue);
                }
                else
                {
                    r_int32 nSelectedRow = selectedRowFirst();
                    selectRowByIndex(min(rowCount() - 1, nSelectedRow + rowCountPerView()), e->modifiers(), e->type());
                }
            }
            break;
        default:
            break;
        }
    }

    void CHpfTableBody::mousePressEvent(QMouseEvent* e)
    {
        CWidget::mousePressEvent(e);

        TK_NULL(m_qTModel);

        if (Qt::LeftButton == e->button())
        {
            r_int32 nRowIndex = yToRowIndex(e->y());
            if (nRowIndex >= 0 && nRowIndex < rowCount())
            {
                selectRowByIndex(nRowIndex, e->modifiers(), e->type());
            }
        }
    }

    void CHpfTableBody::mouseDoubleClickEvent(QMouseEvent* e)
    {
        CWidget::mouseDoubleClickEvent(e);

        TK_NULL(m_qTModel);

        if (Qt::LeftButton == e->button())
        {
            r_int32 nRowIndex = yToRowIndex(e->y());
            if (nRowIndex >= 0 && nRowIndex < rowCount())
            {
                selectRowByIndex(nRowIndex, e->modifiers(), e->type());
                deliverEvent(EVT_TABLE_ROW_DOUBLE_CLICKED, m_pTable->id(), nRowIndex);
            }
        }
    }

    void CHpfTableBody::handleKeyUpDown(QKeyEvent* e)
    {
        TK_NULL(e);

        r_int32 nSelectedRow = selectedRowFirst();
        if (Qt::Key_Up == e->key() && nSelectedRow <= 0)
        {
            return;
        }
        else if (Qt::Key_Down == e->key() && (nSelectedRow < 0 || nSelectedRow > (rowCount() - 1)))
        {
            return;
        }

        r_int8 nDiff = (Qt::Key_Up == e->key() ? -1 : 1);
        r_int32 nStartRowIndex = rowStartIndex();
        r_int32 nEndRowIndex = rowEndIndex(false, height());

        if (nSelectedRow < nStartRowIndex || nSelectedRow > nEndRowIndex)
        {
            r_int32 nNextRowIndex = (Qt::Key_Up == e->key() ? nEndRowIndex : nStartRowIndex);
            if (Qt::Key_Down == e->key())
            {
                selectRowByIndex(nNextRowIndex, e->modifiers(), e->type());
            }
            else
            {
                r_int32 nDeta = height() % rowHeight();
                if (nDeta > rowHeight() / 2)
                {
                    selectRowByIndex(nNextRowIndex, e->modifiers(), e->type());
                }
                else
                {
                    selectRowByIndex(nNextRowIndex - 1, e->modifiers(), e->type());
                }
            }
        }
        else
        {
            selectRowByIndex(nSelectedRow + nDiff, e->modifiers(), e->type());
        }
    }

    void CHpfTableBody::selectRowByIndex(r_int32 nRowIndex, Qt::KeyboardModifiers modifiers, QEvent::Type eType)
    {
        if (nRowIndex < 0)
        {
            return;
        }

        TK_NULL(m_qTModel);

        bool bCtrl = (modifiers & Qt::ControlModifier);
        bool bShift = (modifiers & Qt::ShiftModifier);
        bool bCtrlKeyEvent = (eType == QEvent::KeyPress || eType == QEvent::KeyRelease) && modifiers == Qt::ControlModifier;

        if (hasFlag(TF_MULTI_SELECT) && !bCtrlKeyEvent)
        {
            if (bCtrl && !bShift)
            {
                if (QEvent::MouseButtonDblClick != eType)
                {
                    selectRowByCtrl(nRowIndex);
                }
            }
            else if (!bCtrl && bShift)
            {
                selectRowByShiftEnd(nRowIndex);
            }
            else
            {
                setSelectedRow(nRowIndex);
            }
        }
        else
        {
            setSelectedRow(nRowIndex);
        }

        updateColumns();
    }

    void CHpfTableBody::setTableModel(CHpfTableModelQtr qModel)
    {
        m_qTModel = qModel;
        initColumns();
    }

    void CHpfTableBody::initColumns()
    {
        if (!m_qTModel)
        {
            return;
        }

        for (r_int32 nID = 0; nID < m_qTModel->columnCount(); ++nID)
        {
            CHpfTableBodyColumn* pColumn = createColumn(nID);
            addColumn(pColumn);
        }
    }

    CHpfTableBodyColumn* CHpfTableBody::createColumn(r_int32 nColID)
    {
        CHpfTableBodyColumn* pColumn = new CHpfTableBodyColumn(nColID, this, this);
        return pColumn;
    }

    r_int32 CHpfTableBody::rowCountPerView() const
    {
        return (qMin<r_int32>(height(), rowTotalHeight()) - borderWidth()) / rowHeightWithLine();
    }

    void CHpfTableBody::updateColumns()
    {
        if (m_pNumberColumn)
            m_pNumberColumn->update();
        if (m_pPlaceholderColumn)
            m_pPlaceholderColumn->update();
        for (CHpfTableBodyColumn* pCol : m_columns)
        {
            if (pCol)
                pCol->update();
        }
    }

    void CHpfTableBody::updateRowRect(r_int32 nRowIndex, r_int32 nRowH)
    {
        if (nRowIndex < 0)
            return;
        QRect rect(0, nRowIndex * nRowH, width(), nRowH);
        if (m_pNumberColumn)
            m_pNumberColumn->update(rect);
        if (m_pPlaceholderColumn)
            m_pPlaceholderColumn->update(rect);
        for (CHpfTableBodyColumn* pCol : m_columns)
        {
            if (pCol)
                pCol->update(rect);
        }
    }

    void CHpfTableBody::mouseMoveEvent(QMouseEvent* e)
    {
        CWidget::mouseMoveEvent(e);

        TK_NULL(m_qTModel);

        r_int32 nRowIndex = yToRowIndex(e->y());
        if (nRowIndex >= 0 && nRowIndex < rowCount())
        {
            r_int32 nOldRow = hoverRow();
            if (nOldRow != nRowIndex)
            {
                setHoverRow(nRowIndex);
                // 仅刷新旧行 + 新行, 避免全列 update() 导致大量重绘
                r_int32 nRH = rowHeightWithLine();
                updateRowRect(nOldRow, nRH);
                updateRowRect(nRowIndex, nRH);
            }
        }
    }

    void CHpfTableBody::enterEvent(QEnterEvent* e)
    {
        CWidget::enterEvent(e);
    }

    void CHpfTableBody::leaveEvent(QEvent* e)
    {
        CWidget::leaveEvent(e);

        r_int32 nOldRow = hoverRow();
        if (nOldRow >= 0)
        {
            setHoverRow(-1);
            // 仅刷新旧行, 不全列重绘
            updateRowRect(nOldRow, rowHeightWithLine());
        }
    }

}
