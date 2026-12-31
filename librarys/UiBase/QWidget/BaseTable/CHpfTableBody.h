/****************************************************************************
 *  @brief   高性能表格表体（High Performance Table Body）
 *
 *  @author  hxp
 *  @date    2025-07-25
 *
 *  @version 4.0  合并 BodyModel，selection/hover 直接管理
 ****************************************************************************/

#ifndef __TKB_LIBRARY_BASETABLE_CHPFTABLEBODY_H__
#define __TKB_LIBRARY_BASETABLE_CHPFTABLEBODY_H__

#include "CTableStruct.h"
#include "IBaseTableBody.h"
#include "CHpfTableModel.h"

namespace tkb
{
    // 前项申明
    class CHpfTable;
    class CHpfTableBodyColumn;
    class IBaseTableDelegate;
    using IBaseTableDelegateQtr = QSharedPointer<IBaseTableDelegate>;

    class DLL_TRANS_BASETABLE CHpfTableBody : public IBaseTableBody
    {
        friend CHpfTable;
        friend class CHpfTableBodyColumn;

    public:
        CHpfTableBody(r_int32 nTableID, CHpfTable* pTable, QWidget* parent = nullptr);
        virtual ~CHpfTableBody();

        void uflagChanged(ETableFlags flags);
        void moveColumn(r_int32 idx, r_int32 nX, r_int32 nWidth);

        r_int32 getWidth(r_int32 idx) const;
        r_int32 rowTotalHeight() const;

        CHpfTableBodyColumn* getColumnByIndex(r_int32 idx) const;

        /// 刷新全部列 (数据变更/闪烁相位切换后调用)
        void updateColumns();

        // === selection / hover（原 BodyModel 自有逻辑） ===
        r_int32 rowStartIndex() const;
        r_int32 rowEndIndex(bool bRender, r_int32 nVisibleHeight = 0) const;
        r_int32 yToRowIndex(r_int32 y) const;
        r_int32 selectedRowFirst() const;
        const set<r_int32>& selectedRows() const { return m_selectedRowIndexs; }
        bool isRowSelected(r_int32 nRowIndex) const;
        void selectRowByCtrl(r_int32 nRowIndex);
        void selectRowByShiftEnd(r_int32 nRowIndex);
        void setSelectedRow(r_int32 nRowIndex);
        void setHoverRow(r_int32 nRowIndex) { m_nHoverRowIndex = nRowIndex; }
        r_int32 hoverRow() const { return m_nHoverRowIndex; }

        // === inline 转发到 TableModel（替代原 BodyModel 代理层） ===
        r_int32 vOffset() const;
        r_int32 rowCount() const { return TK_GETFUNC(m_qTModel, rowCount, 0); }
        r_int32 rowHeight() const { return TK_GETFUNC(m_qTModel, rowHeight, 12); }
        r_int32 borderWidth() const { return TK_GETFUNC(m_qTModel, borderWidth, 1); }
        r_int32 rowHeightWithLine() const { return TK_GETFUNC(m_qTModel, rowHeightWithLine, 13); }
        bool hasFlag(ETableFlag flag) const;
        CHpfTableModelQtr tableModel() const { return m_qTModel; }
        QString getDisplayQString(r_int32 nColID, r_int32 nRowIndex) const
        { return TK_GETFUNC(m_qTModel, getDisplayQString, "", nColID, nRowIndex); }
        EThemeFont columnFont(r_int32 nColID) const
        { return TK_GETFUNC(m_qTModel, columnFont, FNT_Normal, nColID); }
        EThemeColor getBackgroundColor(r_int32 nRowIndex) const
        { return TK_GETFUNC(m_qTModel, getBackgroundColor, CLR_NONE, nRowIndex); }
        EThemeColor getHoverColor() const
        { return TK_GETFUNC(m_qTModel, getHoverColor, CLR_TABLE_HoverRow); }
        EThemeColor getSelectedColor() const
        { return TK_GETFUNC(m_qTModel, getSelectedColor, CLR_TABLE_SelectedBg); }

        IBaseTableDataQtr getDataByIndex(r_int32 nRowIndex) const
        { return TK_GETFUNC(m_qTModel, getDataByIndex, IBaseTableDataQtr(), nRowIndex); }

    protected:
        virtual void keyPressEvent(QKeyEvent* e) override;
        virtual void mousePressEvent(QMouseEvent* e) override;
        virtual void mouseDoubleClickEvent(QMouseEvent* e) override;
        virtual void mouseMoveEvent(QMouseEvent* e) override;
        virtual void enterEvent(QEnterEvent* e) override;
        virtual void leaveEvent(QEvent* e) override;

        void handleKeyUpDown(QKeyEvent* e);
        void selectRowByIndex(r_int32 nRowIndex, Qt::KeyboardModifiers modifiers, QEvent::Type eType);
        void setTableModel(CHpfTableModelQtr qModel);

        void initColumns();
        CHpfTableBodyColumn* createColumn(r_int32 nColID);

        r_int32 rowCountPerView() const;

        // 仅刷新指定行的矩形区域 (hover 行变化时避免全列重绘)
        void updateRowRect(r_int32 nRowIndex, r_int32 nRowH);

    private:
        const CHpfTable*                                m_pTable;
        CHpfTableModelQtr                               m_qTModel;

        // selection / hover 状态（原 BodyModel 自有成员）
        r_int32                                         m_nShiftStartRowIndex;
        set<r_int32>                                    m_selectedRowIndexs;
        r_int32                                         m_nHoverRowIndex;
    };
}
#endif // __TKB_LIBRARY_BASETABLE_CHPFTABLEBODY_H__
