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
        CHpfTableHeaderColumn(int nID, const QString& qsName, CHpfTableModelQtr qModel, QWidget* parent = nullptr);
        virtual ~CHpfTableHeaderColumn();

        int id();
        int mWidth() const;
        void setShowSeparator(bool bShow);

    protected:
        virtual void paintEvent(QPaintEvent* e);

    private:
        int                                         m_nID;
        CSimpleTextImpl                             m_text;
        CHpfTableModelQtr                           m_qModel;
        bool                                        m_bShowSeparator = false;
    };
}
#endif // __TKB_LIBRARY_BASETABLE_CHPFTABLEHEADECOLUMN_H__
