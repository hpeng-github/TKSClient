#include "CHpfTableHeader.h"
#include "CHpfTableHeaderColumn.h"

namespace tkb
{
    /************************************************************************/
    /* class CHpfTableHeader                                                */
    /************************************************************************/
    CHpfTableHeader::CHpfTableHeader(r_int32 nTableID, CHpfTable* pTable, QWidget* parent/* = nullptr*/)
        : IBaseTableHeader(nTableID)
        , m_pTable(pTable)
        , m_qTModel(nullptr)
    {
        m_pNumberColumn = new CHpfTableHeaderColumn(TABLE_NUMBER_COL_ID, "", m_qTModel, this);
        m_pPlaceholderColumn = new CHpfTableHeaderColumn(TABLE_PLACEHOLDER_COL_ID, "", m_qTModel, this);
    }

    CHpfTableHeader::~CHpfTableHeader()
    {

    }

    void CHpfTableHeader::addColumn(r_int32 nID, const QString& qsName)
    {
        CHpfTableHeaderColumn* pColumn = createHeader(nID, qsName);
        addHColumn(pColumn);
    }

    void CHpfTableHeader::moveColumn(r_int32 idx, r_int32 nX, r_int32 nWidth)
    {
        CHpfTableHeaderColumn* pColumn = getColumnByIndex(idx);
        TK_CALLFUNC(pColumn, setGeometry, nX, 0, nWidth, mHeight());
        pColumn->setVisible(nWidth > 0);  // 宽度为0时隐藏, 避免无效绘制
    }

    void CHpfTableHeader::setTableModel(CHpfTableModelQtr qModel)
    {
        m_qTModel = qModel;
        TK_CALLFUNC(m_pNumberColumn, setTableModel, qModel);
        TK_CALLFUNC(m_pPlaceholderColumn, setTableModel, qModel);
        initHeaders();
    }

    r_int32 CHpfTableHeader::mHeight()
    {
        return TABLE_DEFAULT_HEADER_HEIGHT + 2;  // 34px，与 IBaseTableHeader setFixedHeight 一致
    }

    r_int32 CHpfTableHeader::getHWidth(r_int32 idx) const
    {
        CHpfTableHeaderColumn* pColumn = getColumnByIndex(idx);
        return TK_GETFUNC(pColumn, mWidth, 0);
    }

    CHpfTableHeaderColumn* CHpfTableHeader::getColumnByIndex(r_int32 idx) const
    {
        if (TABLE_NUMBER_COL_ID == idx)
        {
            return m_pNumberColumn;
        }
        else if (TABLE_PLACEHOLDER_COL_ID == idx)
        {
            return m_pPlaceholderColumn;
        }
        else if (m_hColumns.size() > idx)
        {
            return m_hColumns[idx];
        }
        return nullptr;
    }

    void CHpfTableHeader::initHeaders()
    {
        if (!m_qTModel)
        {
            return;
        }

        for (r_int32 nID = 0; nID < m_qTModel->columnCount(); ++nID)
        {
            CHpfTableHeaderColumn* pCell = createHeader(nID, m_qTModel->columnHeader(nID));
            addHColumn(pCell);
        }
    }

    CHpfTableHeaderColumn* CHpfTableHeader::createHeader(r_int32 nColID, const QString& qsName)
    {
        CHpfTableHeaderColumn* pCell = new CHpfTableHeaderColumn(nColID, qsName, m_qTModel, this);
        return pCell;
    }

    void CHpfTableHeader::uflagChanged(ETableFlags flags)
    {
        TK_CALLFUNC(m_pNumberColumn, setVisible, flags & TF_SHOW_NUMBER);
        TK_CALLFUNC(m_pPlaceholderColumn, setVisible, flags & TF_SHOW_PLACEHOLDER);

        bool bSep = flags & TF_SHOW_HEADER_SEPARATOR;
        TK_CALLFUNC(m_pNumberColumn, setShowSeparator, bSep);
        TK_CALLFUNC(m_pPlaceholderColumn, setShowSeparator, bSep);

        bool bResizable = flags & TF_COLUMN_RESIZABLE;
        bool bSortable = flags & TF_HEADER_SORTABLE;
        for (CHpfTableHeaderColumn* pCol : m_hColumns)
        {
            TK_CALLFUNC(pCol, setShowSeparator, bSep);
            TK_CALLFUNC(pCol, setResizable, bResizable);
            TK_CALLFUNC(pCol, setSortable, bSortable);
        }
    }

    void CHpfTableHeader::resetLayout(QSize sz)
    {
        CWidget::resetLayout(sz);

        deliverEvent(EVT_TABLE_COLUMN_ORDER_CHANGE);
    }
}
