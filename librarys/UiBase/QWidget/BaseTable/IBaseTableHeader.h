/****************************************************************************
 *  @brief   表格头部基类（Base Table Header）
 *
 *  @author  hxp
 *  @date    2025-07-19
 *
 *  @notes
 *    - 2.0：去模板化，直接持有 CHpfTableHeaderColumn
 *    - 3.0：删除 HeaderModel 空壳，列直接持有 TableModel
 ****************************************************************************/

#ifndef __TKB_LIBRARY_BASETABLE_IBASETABLEHEADER_H__
#define __TKB_LIBRARY_BASETABLE_IBASETABLEHEADER_H__

#include <QWidget/BaseWidget/CWidget.h>
#include "CHpfTableHeaderColumn.h"

namespace tkb
{
    class IBaseTableHeader : public CWidget
    {
    public:
        IBaseTableHeader(r_int32 nTableID, QWidget* parent = nullptr)
            : CWidget("i_base_table_header", parent)
            , m_pNumberColumn(nullptr)
            , m_pPlaceholderColumn(nullptr)
        {
            setFixedHeight(34);
        }

        virtual ~IBaseTableHeader() = default;

        void addHColumn(CHpfTableHeaderColumn* pCell);
        void addVColumn(CHpfTableHeaderColumn* pCell);

        const QVector<CHpfTableHeaderColumn*>& getHCells() const { return m_hColumns; }
        const QVector<CHpfTableHeaderColumn*>& getVCells() const { return m_vColumns; }

    protected:
        CHpfTableHeaderColumn*                     m_pNumberColumn;
        CHpfTableHeaderColumn*                     m_pPlaceholderColumn;
        QVector<CHpfTableHeaderColumn*>            m_hColumns;
        QMap<r_int32, CHpfTableHeaderColumn*>      m_hId2Columns;

        QVector<CHpfTableHeaderColumn*>            m_vColumns;
        QMap<r_int32, CHpfTableHeaderColumn*>      m_vId2Columns;
    };

    inline void IBaseTableHeader::addHColumn(CHpfTableHeaderColumn* pCell)
    {
        if (pCell)
        {
            m_hColumns.push_back(pCell);
            m_hId2Columns[pCell->id()] = pCell;
        }
    }

    inline void IBaseTableHeader::addVColumn(CHpfTableHeaderColumn* pCell)
    {
        if (pCell)
        {
            m_vColumns.push_back(pCell);
            m_vId2Columns[pCell->id()] = pCell;
        }
    }
}

#endif // __TKB_LIBRARY_BASETABLE_IBASETABLEHEADER_H__
