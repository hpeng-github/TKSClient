/****************************************************************************
 *  @brief   高性能表格数据列（High Performance Table Data COLUMN）
 *
 *  @author  hxp
 *  @date    2025-08-25
 *
 *  @version 4.0  持有 Body 指针（替代 BodyModel）
 ****************************************************************************/

#ifndef __TKB_LIBRARY_BASETABLE_CHPFTABLEBODYCOLUMN_H__
#define __TKB_LIBRARY_BASETABLE_CHPFTABLEBODYCOLUMN_H__

#include <QWidget/BaseWidget/CWidget.h>

namespace tkb
{
    // 前项申明
    class CHpfTableBody;
    class IBaseTableDelegate;
    using IBaseTableDelegateQtr = QSharedPointer<IBaseTableDelegate>;

    class DLL_TRANS_BASETABLE CHpfTableBodyColumn : public CWidget
    {
    public:
        CHpfTableBodyColumn(r_int32 nID, CHpfTableBody* pBody, QWidget* parent = nullptr);
        virtual ~CHpfTableBodyColumn();

        r_int32 id() const;
        r_int32 rowHeight() const;
        r_int32 rowTotalHeight() const;

        r_int32 rowStartIndex() const;
        r_int32 rowEndIndex(bool bRender) const;

        r_int32 rowCount() const;
        r_int32 getAdaptiveWidth(bool bEstimate = true) const;
        r_int32 getAdaptiveRowWidth(r_int32 nRowIndex) const;

        QRect cellRect(r_int32 nRowIndex) const;

        void setDelegate(IBaseTableDelegateQtr qDelegate);

    protected:
        virtual void paintEvent(QPaintEvent* e);

        r_int32 vOffset() const;
        QRect cellRectOuter(r_int32 nRowIndex) const;
        QRect cellRectInner(r_int32 nRowIndex) const;

    private:
        const r_int32                               m_nID;
        bool                                    m_bLocked;
        IBaseTableDelegateQtr                   m_qDelegate;
        CHpfTableBody*                          m_pBody;
    };
}
#endif // __TKB_LIBRARY_BASETABLE_CHPFTABLEBODYCOLUMN_H__
