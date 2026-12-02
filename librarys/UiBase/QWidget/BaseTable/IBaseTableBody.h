/****************************************************************************
 *  @brief   表格内容基类（Base Table Body）
 *
 *  @author  hxp
 *  @date    2025-07-19
 *
 *  @notes
 *    - 2.0：去模板化
 *    - 4.0：合并 BodyModel，selection/hover 状态归 Body 管理
 ****************************************************************************/

#ifndef __TKB_LIBRARY_BASETABLE_IBASETABLEBODY_H__
#define __TKB_LIBRARY_BASETABLE_IBASETABLEBODY_H__

#include <QWidget/BaseWidget/CWidget.h>
#include "CHpfTableBodyColumn.h"

namespace tkb
{
    class IBaseTableBody : public CWidget
    {
    public:
        IBaseTableBody(r_int32 nTableID, QWidget* parent = nullptr)
            : CWidget("i_base_table_body", parent)
            , m_pNumberColumn(nullptr)
            , m_pPlaceholderColumn(nullptr)
        {}

        virtual ~IBaseTableBody() = default;

        void addColumn(CHpfTableBodyColumn* pColumn);

        const QVector<CHpfTableBodyColumn*>& getColumns() const { return m_columns; }

    protected:
        CHpfTableBodyColumn*                    m_pNumberColumn;
        CHpfTableBodyColumn*                    m_pPlaceholderColumn;
        QVector<CHpfTableBodyColumn*>           m_columns;
        QMap<r_int32, CHpfTableBodyColumn*>     m_id2Columns;
    };

    inline void IBaseTableBody::addColumn(CHpfTableBodyColumn* pColumn)
    {
        if (pColumn)
        {
            m_columns.push_back(pColumn);
            m_id2Columns[pColumn->id()] = pColumn;
        }
    }
}

#endif // __TKB_LIBRARY_BASETABLE_IBASETABLEBODY_H__
