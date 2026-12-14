/****************************************************************************
 *  @brief   表格代理控件（Table Delegate）
 *
 *  @author  hxp
 *  @date    2025-09-24
 *
 *  @version 4.0  持有 Body 指针（替代 BodyModel）
 ****************************************************************************/

#ifndef __TKB_LIBRARY_BASETABLE_IBASETABLEDELEGATE_H__
#define __TKB_LIBRARY_BASETABLE_IBASETABLEDELEGATE_H__

#include "../CTableStruct.h"

namespace tkb
{
    // 前项申明
    class CHpfTableBody;

    class DLL_TRANS_BASETABLE IBaseTableDelegate
    {
    public:
        IBaseTableDelegate(r_int32 nColID, CHpfTableBody* pBody);
        virtual ~IBaseTableDelegate();

        virtual void handlePaint(QPainter& painter, r_int32 nRowIndex, const QRect& rect, r_uint64 fntHash, const QFont& fnt, const IBaseTableDataQtr& qData);

        // 列内边距（左右各一份），派生类可覆盖以适配窄面板
        virtual r_int32 columnMargin() const { return TABLE_COL_MINIMUM_MARGIN; }

    protected:
        const r_int32                           m_nColumnID;
        CHpfTableBody*                          m_pBody;
    };
    using IBaseTableDelegateQtr = QSharedPointer<IBaseTableDelegate>;
}
#endif // __TKB_LIBRARY_BASETABLE_IBASETABLEDELEGATE_H__
