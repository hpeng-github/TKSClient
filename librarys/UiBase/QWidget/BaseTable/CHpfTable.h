/****************************************************************************
 *  @brief   高性能表格基类（High-Performance Table Base Class）
 *
 *  @author  hxp
 *  @date    2025-07-21
 *
 *  @version 5.0  vOffset/columnWidths 归 Table（视图状态归视图）
 ****************************************************************************/

#ifndef __TKB_LIBRARY_BASETABLE_CHPFTABLE_H__
#define __TKB_LIBRARY_BASETABLE_CHPFTABLE_H__

#include "IBaseTable.h"
#include "CHpfTableHeader.h"
#include "CHpfTableBody.h"
#include "CHpfTableModel.h"
#include <utils/Auxiliary/IncSumContainer.h>
#include <QTimer>

namespace tkb
{
    class DLL_TRANS_BASETABLE CHpfTable : public IBaseTable
    {
        friend class CHpfTableHeader;
        friend class CHpfTableBody;

    public:
        CHpfTable(r_int32 nID, QWidget* parent = nullptr, ETableFlags flags = TF_HPF_DEFAULT);
        virtual ~CHpfTable();

        virtual void adjustColumnWidth() override;

        // 视图状态（原 TableModel 中的视图属性）
        r_int32 vOffset() const { return m_nVOffset; }
        void setVOffset(r_int32 nOffset) { m_nVOffset = nOffset; }
        r_int32 columnWidths() const { return m_columnWidths.sum(); }
        r_int32 columnWidth(r_int32 nColID) const { return m_columnWidths.value(nColID); }
        void updateColumnWidth(r_int32 nColID, r_int32 nWidth) { m_columnWidths.update(nColID, nWidth); }

        /// 设置列可见性 (隐藏时列宽设为0并 setVisible(false), 显示时恢复自适应宽度)
        void setColumnVisible(r_int32 nColID, bool bVisible);

        /// 设置列跨列数 (默认表体 TP_BODY, nSpan>=1; 1=不跨列)
        /// nSpan>1 时该列占据后续 nSpan-1 列的宽度, 被覆盖列在该部分隐藏。
        /// 表头与表体默认独立: 只合并表体时用默认 TP_BODY, 表头仍逐列显示标题
        void setColumnSpan(r_int32 nColID, r_int32 nSpan, TablePart part = TP_BODY);

        /// 获取列跨列数 (>=1)
        r_int32 columnSpan(r_int32 nColID, TablePart part = TP_BODY) const;

        // 用已设置的列宽重新排列列（非自适应模式）
        virtual void applyColumnLayout();

        // 自适应后等比缩放列宽以适配目标宽度（nTargetWidth<=0 时用自身宽度）
        virtual void fitColumnWidthsToWidth(r_int32 nTargetWidth = 0);

        /// 清空表格数据 (清 model + 刷新视图)
        virtual void clear() override;

        // ========== 统一刷新频率控制 ==========
        /// 设置数据刷新间隔 (毫秒), 0=禁用自动刷新
        void setRefreshInterval(r_int32 nMsec);

        /// 获取当前刷新间隔
        r_int32 refreshInterval() const { return m_nRefreshInterval; }

        /// 标记数据脏 (子类在数据变更后调用, 定时器到期时统一刷新)
        void markDataDirty();

        /// 当前是否有脏数据
        bool isDataDirty() const { return m_bDataDirty; }

    protected:
        virtual void paintEvent(QPaintEvent* e) override;
        virtual void wheelEvent(QWheelEvent* e) override;
        virtual void keyPressEvent(QKeyEvent* e) override;
        virtual void showEvent(QShowEvent* e) override;
        virtual void hideEvent(QHideEvent* e) override;

        virtual void resetLayout(QSize sz) override;
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;

        virtual void recalcAndUpdate(QSize sz);
        virtual void resetScrollBar(QSize sz);

        /// 数据刷新 tick (定时器到期时调用), 子类可 override 自定义刷新逻辑
        virtual void onRefreshTick();

        void resetVScrollMinStep();
        void updateScrollBarState(bool bHorizontal);
        void moveColumns(r_int32 nStartIndex = 0, bool bAdaptive = false);

    protected:
        void setTableModel(QSharedPointer<CHpfTableModel> pModel);

        r_int32 rowCount() const;
        r_int32 columnCount() const;
        r_int32 getColumnWidth(r_int32 idx, bool bAdaptive = false);

        /// 模型指针 (protected, 子类可直接使用; 存基类指针, 子类按需 cast)
        QSharedPointer<CHpfTableModel>                          m_pModel;

        // 统一刷新控制
        QTimer*                                                 m_pRefreshTimer;
        r_int32                                                     m_nRefreshInterval;   // 0=未启用
        bool                                                    m_bDataDirty;

    private:
        /// 标记被跨列覆盖的列 (跨列列之后 span-1 列在对应部分隐藏)
        void markSpanCoveredColumns(TablePart part, r_int32 nCount, QVector<bool>& vCovered) const;

        /// 计算列在指定部分的实际布局宽度 (被覆盖列=0; 跨列列=覆盖列宽度之和)
        r_int32 calcSpanLayoutWidth(const QVector<r_int32>& vWidths, r_int32 idx,
                                    bool bCovered, TablePart part) const;

        // 视图状态（从 TableModel 迁移）
        r_int32                                                 m_nVOffset;
        tku::TIncSumMap<r_int32>                                m_columnWidths;
        bool                                                    m_bColumnWidthInited;  // 列宽是否已初始化
        QMap<r_int32, r_int32>                                  m_headerColumnSpans;   // 表头列跨列数 (colID -> span, >1 生效)
        QMap<r_int32, r_int32>                                  m_bodyColumnSpans;     // 表体列跨列数 (colID -> span, >1 生效)
    };
}
#endif // __TKB_LIBRARY_BASETABLE_CHPFTABLE_H__
