#include "CHpfTable.h"
#include <UiBase/QWidget/BaseWidget/CScrollBar.h>

namespace tkb
{
    /************************************************************************/
    /* class CHpfTable                                                      */
    /************************************************************************/
    CHpfTable::CHpfTable(r_int32 nID, QWidget* parent /*= nullptr*/, ETableFlags flags/* = TF_HPF_DEFAULT*/)
        : IBaseTable(nID, parent, flags)
        , m_pModel(nullptr)
        , m_nRefreshInterval(0)
        , m_nVOffset(0)
        , m_pRefreshTimer(nullptr)
        , m_bDataDirty(false)
        , m_bColumnWidthInited(false)
    {
        m_header = new CHpfTableHeader(0, this, m_pWidgetList);
        m_body = new CHpfTableBody(1, this, m_pWidgetList);

        combinePartWidgets();
        uflagChanged(uflags());
    }

    CHpfTable::~CHpfTable()
    {
        if (m_pRefreshTimer)
        {
            m_pRefreshTimer->stop();
            delete m_pRefreshTimer;
            m_pRefreshTimer = nullptr;
        }
    }

    void CHpfTable::setRefreshInterval(r_int32 nMsec)
    {
        m_nRefreshInterval = nMsec;
        if (nMsec <= 0)
        {
            if (m_pRefreshTimer)
                m_pRefreshTimer->stop();
            return;
        }

        if (!m_pRefreshTimer)
        {
            m_pRefreshTimer = new QTimer(this);
            m_pRefreshTimer->setSingleShot(false);
            connect(m_pRefreshTimer, &QTimer::timeout, this, [this]() {
                onRefreshTick();
            });
        }
        m_pRefreshTimer->setInterval(nMsec);
        if (!m_pRefreshTimer->isActive())
            m_pRefreshTimer->start();
    }

    void CHpfTable::markDataDirty()
    {
        m_bDataDirty = true;
    }

    void CHpfTable::onRefreshTick()
    {
        m_bDataDirty = false;
        // 双缓冲: live → display, 然后重绘
        if (m_pModel)
            m_pModel->snapshotAllDisplay();
        if (m_body)
            m_body->updateColumns();
    }

    void CHpfTable::setTableModel(QSharedPointer<CHpfTableModel> pModel)
    {
        m_pModel = pModel;
        m_bColumnWidthInited = false;  // 新模型, 列宽需重新初始化

        TK_CALLFUNC(m_header, setTableModel, pModel);
        TK_CALLFUNC(m_body, setTableModel, pModel);

        uflagChanged(uflags());  // 传播 flags 到新创建的列
        resetVScrollMinStep();
    }

    r_int32 CHpfTable::rowCount() const
    {
        return TK_GETFUNC(m_pModel, rowCount, 0);
    }

    r_int32 CHpfTable::columnCount() const
    {
        return TK_GETFUNC(m_pModel, columnCount, 0);
    }

    r_int32 CHpfTable::getColumnWidth(r_int32 idx, bool bAdaptive/* = false*/)
    {
        TK_NULL(m_pModel, 0);

        if (bAdaptive)
        {
            r_int32 nHeaderWidth = TK_GETFUNC(m_header, getHWidth, 0, idx);
            r_int32 nBodyWidth = TK_GETFUNC(m_body, getWidth, 0, idx);
            r_int32 nStatWidth = 0;
            r_int32 nWidth = max(nHeaderWidth, max(nBodyWidth, nStatWidth));
            updateColumnWidth(idx, nWidth);
            return nWidth;
        }
        else
        {
            return columnWidth(idx);
        }
    }

    void CHpfTable::paintEvent(QPaintEvent* e)
    {
        IBaseTable::paintEvent(e);
    }

    void CHpfTable::wheelEvent(QWheelEvent* e)
    {
        if (m_pVScrollBar && m_pVScrollBar->isVisible())
        {
            r_int32 nDeltaY = e->angleDelta().y();

            r_int32 nDegrees = nDeltaY / 8; // 降低灵敏度
            r_int32 nSteps = (-1) * nDegrees / 15;
            r_int32 nNewValue = m_pVScrollBar->value()
                + m_pVScrollBar->singleStep()
                * nSteps
                * m_pVScrollBar->wheelMultiple();

            m_pVScrollBar->setValue(nNewValue);
        }
        e->accept();
    }

    void CHpfTable::keyPressEvent(QKeyEvent* e)
    {
        IBaseTable::keyPressEvent(e);
    }

    void CHpfTable::resetLayout(QSize sz)
    {
        recalcAndUpdate(sz);
    }

    bool CHpfTable::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        switch (nEventID)
        {
        case EVT_TABLE_COLUMN_ORDER_CHANGE:
            {
                recalcAndUpdate(size());
            }
            return true;
        case EVT_SCROLLBAR_VALUE_CHANGED:
            {
                if (TABLE_WIDGET_ID_SCROLL_H == nSenderID)
                {
                    updateScrollBarState(false);
                }
                else if (TABLE_WIDGET_ID_SCROLL_V == nSenderID)
                {
                    updateScrollBarState(false);
                }
            }
            return true;
        default:
            break;
        }
        return IBaseTable::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    void CHpfTable::recalcAndUpdate(QSize sz)
    {
        resetScrollBar(sz);
        // 首次显示时列宽尚未初始化, 根据表头文字自适应计算;
        // adjustColumnWidth 内部会调 moveColumns(0, true), 无需再调
        if (!m_bColumnWidthInited)
            adjustColumnWidth();
        else
            moveColumns();
    }

    void CHpfTable::resetScrollBar(QSize sz)
    {
        TK_NULL(m_pVScrollBar);
        TK_NULL(m_pHScrollBar);
        TK_NULL(m_pWidgetList);
        TK_NULL(m_body);

        m_pVScrollBar->setMinimum(0);
        m_pVScrollBar->setMaximum(m_body->rowTotalHeight());

        r_int32 nBodyWidth = sz.width();
        nBodyWidth -= (m_pVScrollBar && m_pVScrollBar->isVisible()) ? m_pVScrollBar->width() : 0;

        bool bShowHScroll = columnWidths() > nBodyWidth;
        bool bHScrollVisible = m_pHScrollBar->isVisible();
        if (bShowHScroll != bHScrollVisible)
        {
            m_pHScrollBar->setVisible(bShowHScroll);
        }
    }

    void CHpfTable::resetVScrollMinStep()
    {
        TK_NULL(m_pVScrollBar);
        TK_NULL(m_pModel);

        m_pVScrollBar->setSingleStep(m_pModel->rowHeightWithLine());
    }

    void CHpfTable::updateScrollBarState(bool bHorizontal)
    {
        TK_NULL(m_pModel);
        TK_NULL(m_body);

        if (bHorizontal)
        {

        }
        else
        {
            TK_NULL(m_pVScrollBar);

            if (!m_pVScrollBar->isVisible())
            {
                return;
            }

            // 保证最上面的行显示
            r_int32 nVerticalPosition = m_pVScrollBar->value();
            if (m_pVScrollBar->maximum() != nVerticalPosition)
            {
                r_int32 nDeta = nVerticalPosition % (m_pModel->rowHeightWithLine());
                nVerticalPosition -= nDeta;
            }

            setVOffset(nVerticalPosition);
            m_body->updateColumns();
        }
    }

    void CHpfTable::moveColumns(r_int32 nStartIndex/* = 0*/, bool bAdaptive/* = false*/)
    {
        TK_NULL(m_pModel);

        r_int32 nX = 0;
        r_int32 nWidth = 0;
        if (hasFlag(TF_SHOW_NUMBER))
        {
            nWidth = getColumnWidth(TABLE_NUMBER_COL_ID, bAdaptive);
            TK_CALLFUNC(m_header, moveColumn, TABLE_NUMBER_COL_ID, nX, nWidth);
            TK_CALLFUNC(m_body, moveColumn, TABLE_NUMBER_COL_ID, nX, nWidth);

            nX += nWidth;
        }

        for (r_int32 idx = 0; idx < m_pModel->columnCount(); ++idx)
        {
            nWidth = getColumnWidth(idx, bAdaptive);
            if (idx < nStartIndex)
            {
                nX += nWidth;
                continue;
            }

            TK_CALLFUNC(m_header, moveColumn, idx, nX, nWidth);
            TK_CALLFUNC(m_body, moveColumn, idx, nX, nWidth);

            nX += nWidth;
        }

        if (hasFlag(TF_SHOW_PLACEHOLDER))
        {
            nWidth = width() - nX;
            TK_CALLFUNC(m_header, moveColumn, TABLE_PLACEHOLDER_COL_ID, nX, nWidth);
            TK_CALLFUNC(m_body, moveColumn, TABLE_PLACEHOLDER_COL_ID, nX, nWidth);
        }
    }

    void CHpfTable::adjustColumnWidth()
    {
        moveColumns(0, true);
        m_bColumnWidthInited = true;
    }

    void CHpfTable::applyColumnLayout()
    {
        moveColumns(0, false);
    }

    void CHpfTable::clear()
    {
        if (m_pModel)
            m_pModel->clearData();
        // 不在此处 update(): 避免在列宽未初始化时触发 paintEvent;
        // 刷新时机由调用者控制 (如 loadInstruments 末尾统一 update)
    }

    void CHpfTable::fitColumnWidthsToWidth(r_int32 nTargetWidth /*= 0*/)
    {
        TK_NULL(m_pModel);

        if (nTargetWidth <= 0)
            nTargetWidth = width();
        if (nTargetWidth <= 0)
            return;  // 控件尚未显示，无法缩放

        r_int32 nTotal = m_columnWidths.sum();
        if (nTotal <= 0 || nTotal <= nTargetWidth)
            return;  // 未超出目标宽度，无需缩放

        // 等比缩放各列
        double dScale = (double)nTargetWidth / nTotal;
        for (r_int32 idx = 0; idx < m_pModel->columnCount(); ++idx)
        {
            r_int32 nNew = (r_int32)(m_columnWidths.value(idx) * dScale);
            nNew = qMax(nNew, 30);  // 最小30px
            updateColumnWidth(idx, nNew);
        }

        moveColumns(0, false);
    }
}