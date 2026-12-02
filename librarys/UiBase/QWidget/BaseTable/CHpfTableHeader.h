/****************************************************************************
 *  @brief   高性能表格表头（High Performance Table Header）
 *
 *  @author  hxp
 *  @date    2025-07-25
 *
 *  @version 2.0  去模板化
 ****************************************************************************/

#ifndef __TKB_LIBRARY_BASETABLE_CHPFTABLEHEADE_H__
#define __TKB_LIBRARY_BASETABLE_CHPFTABLEHEADE_H__

#include "CTableStruct.h"
#include "IBaseTableHeader.h"
#include "CHpfTableModel.h"

namespace tkb
{
    // 前项申明
    class CHpfTable;

    class DLL_TRANS_BASETABLE CHpfTableHeader : public IBaseTableHeader
    {
    public:
        CHpfTableHeader(r_int32 nTableID, CHpfTable* pTable, QWidget* parent = nullptr);
        virtual ~CHpfTableHeader();

        void uflagChanged(ETableFlags flags);
        void setTableModel(CHpfTableModelQtr qModel);
        void addColumn(r_int32 nID, const QString& qsName);

        void moveColumn(r_int32 idx, r_int32 nX, r_int32 nWidth);

        r_int32 mHeight();
        r_int32 getHWidth(r_int32 idx) const;

        CHpfTableHeaderColumn* getColumnByIndex(r_int32 idx) const;

    protected:
        virtual void resetLayout(QSize size);

    protected:
        void initHeaders();
        CHpfTableHeaderColumn* createHeader(r_int32 nColID, const QString& qsName);

    private:
        CHpfTableModelQtr                               m_qTModel;
        const CHpfTable*                                m_pTable;
    };
}
#endif // __TKB_LIBRARY_BASETABLE_CHPFTABLEHEADE_H__
