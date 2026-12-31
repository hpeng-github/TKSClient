/****************************************************************************
 *  @brief   高性能表格表头单元格（High Performance Table Header Cell）
 *
 *  @author  hxp
 *  @date    2025-07-25
 *
 *  @version 3.0  直接持有 TableModel（删除 HeaderModel 空壳）
 *  @version 4.0  支持拖拽列宽 + 点击表头排序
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
        void setTableModel(CHpfTableModelQtr qModel);

        /// 设置是否允许拖拽列宽
        void setResizable(bool bResizable) { m_bResizable = bResizable; }

        /// 设置是否允许点击排序
        void setSortable(bool bSortable) { m_bSortable = bSortable; }

        /// 设置表头文字对齐方式 (默认居中; 可设为左/右对齐以与列数据保持一致)
        void setTextAlign(EAligns eAlign, r_int32 nMargin = 6)
        {
            m_eAlign = eAlign;
            m_nTextMargin = nMargin;
            update();
        }

    protected:
        virtual void paintEvent(QPaintEvent* e) override;
        virtual void mousePressEvent(QMouseEvent* e) override;
        virtual void mouseMoveEvent(QMouseEvent* e) override;
        virtual void mouseReleaseEvent(QMouseEvent* e) override;

    private:
        /// 鼠标位置是否在右边缘拖拽区域
        bool isNearRightEdge(r_int32 nX) const;

        r_int32                                         m_nID;
        CSimpleTextImpl                             m_text;
        CHpfTableModelQtr                           m_qModel;
        bool                                        m_bShowSeparator;
        bool                                        m_bResizable;
        bool                                        m_bSortable;
        EAligns                                     m_eAlign;       // 表头文字对齐方式
        r_int32                                     m_nTextMargin;  // 非居中时的左右边距

        // 拖拽状态
        bool                                        m_bDragging;
        r_int32                                     m_nDragStartGlobalX;
        r_int32                                     m_nDragStartWidth;

        // 点击状态 (区分点击与拖拽)
        bool                                        m_bPressed;
        QPoint                                      m_pressPos;
    };
}
#endif // __TKB_LIBRARY_BASETABLE_CHPFTABLEHEADECOLUMN_H__
