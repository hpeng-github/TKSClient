/****************************************************************************
 *  @brief   高性能表格表头单元格（High Performance Table Header Cell）
 *
 *  @author  hxp
 *  @date    2025-07-25
 *
 *  @version 3.0  直接持有 TableModel（删除 HeaderModel 空壳）
 ****************************************************************************/

#ifndef __TKB_LIBRARY_BASETABLE_CHPFTABLEHEADECOLUMN_H__
#define __TKB_LIBRARY_BASETABLE_CHPFTABLEHEADECOLUMN_H__

#include "CTableDef.h"
#include "CTableStruct.h"
#include <UiBase/utils_ui/commonStruct.h>
#include <QWidget/BaseWidget/CWidget.h>

namespace tkb
{
    // 前项申明
    class CHpfTableModel;
    using CHpfTableModelQtr = QSharedPointer<CHpfTableModel>;

    class DLL_TRANS_BASETABLE CHpfTableHeaderColumn : public CWidget
    {
    public:
        CHpfTableHeaderColumn(r_int32 nID, const QString& qsName, CHpfTableModelQtr qModel, QWidget* parent = nullptr);
        virtual ~CHpfTableHeaderColumn();

        r_int32 id();
        r_int32 mWidth() const;
        void setShowSeparator(bool bShow);

    protected:
        virtual void paintEvent(QPaintEvent* e);

    private:
        r_int32                                         m_nID;
        CSimpleTextImpl                             m_text;
        CHpfTableModelQtr                           m_qModel;
        bool                                        m_bShowSeparator;
    };
}
#endif // __TKB_LIBRARY_BASETABLE_CHPFTABLEHEADECOLUMN_H__
