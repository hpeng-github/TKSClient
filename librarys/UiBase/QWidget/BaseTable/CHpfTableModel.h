/****************************************************************************
 *  @brief   高性能表格model（High Performance Table Model）
 *
 *  @author  hxp
 *  @date    2025-08-04
 *
 *  @details
 *    用于高性能表格相关属性和数据
 *
 *  @notes
 *    - 1.0：none
 *
 ****************************************************************************/

#ifndef __TKB_LIBRARY_BASETABLE_CHPFTABLEMODEL_H__
#define __TKB_LIBRARY_BASETABLE_CHPFTABLEMODEL_H__

#include "CTableStruct.h"
#include <utils/Auxiliary/IncSumContainer.h>

namespace tkb
{
    // 前置申明
    enum EThemeFont;
    enum EThemeColor;
    class CHpfTableModel;

    class DLL_TRANS_BASETABLE CHpfDataCompareTraits
    {
    public:
        CHpfDataCompareTraits(CHpfTableModel* pModel);

        virtual r_int32 compare(const IBaseTableDataQtr& left, const IBaseTableDataQtr& right) const;

    protected:
        CHpfTableModel*                     m_pModel;
    };
    using CHpfDataCompareTraitsQtr = QSharedPointer<CHpfDataCompareTraits>;


    // 排序方向常量 (避免直接使用 Qt 枚举值作为魔法数字)
    constexpr r_int8 TABLE_SORT_ASCENDING = 0;    // Qt::AscendingOrder
    constexpr r_int8 TABLE_SORT_DESCENDING = 1;   // Qt::DescendingOrder
    constexpr r_int32 TABLE_SORT_COLUMN_NONE = -1; // 未指定排序列(使用默认排序)


    class DLL_TRANS_BASETABLE CHpfTableModel
    {
    public:
        CHpfTableModel(r_int8 nSortOrder = Qt::DescendingOrder);
        virtual ~CHpfTableModel();

        virtual r_int32 columnCount() const = 0;
        virtual QString columnHeader(r_int32 nColID) const = 0;
        virtual QVariant::Type columnType(r_int32 nColID) const = 0;
        virtual EThemeFont columnFont(r_int32 nColID) const;
        virtual EThemeColor getBackgroundColor(r_int32 nRowIndex) const;
        /// hover 行背景色 (子类可 override, 默认 CLR_TABLE_HoverRow)
        virtual EThemeColor getHoverColor() const;
        /// 选中行背景色 (子类可 override, 默认 CLR_TABLE_SelectedBg)
        virtual EThemeColor getSelectedColor() const;
        /// 表头背景色 (子类可 override, 默认 CLR_TABLE_HeaderBg)
        virtual EThemeColor getHeaderBackgroundColor() const;

        virtual r_int32 rowHeight() const;
        virtual r_int32 rowTotalHeight() const; // 总行高
        virtual r_int32 borderWidth() const;
        virtual r_int32 rowHeightWithLine() const;
        virtual r_int32 customCompare(const IBaseTableDataQtr& left, const IBaseTableDataQtr& right) const;

        /// 列排序比较 (sortColumn() >= 0 时由 compare traits 调用)
        /// 子类可 override 实现按列数据做数值/字符串比较; 默认比较 displayQString
        virtual r_int32 columnCompare(const IBaseTableDataQtr& left, const IBaseTableDataQtr& right) const;

        virtual bool isCustomSort() const;
        virtual bool isAscendingOrder() const;

        // ========== 列排序控制 ==========
        r_int32 sortColumn() const { return m_nSortColumn; }
        r_int8 sortOrder() const { return m_nSortOrder; }

        /// 设置排序列 (同列切换升降序, 新列默认降序), 并重新排序已有数据
        void setSortColumn(r_int32 nColID);

        /// 直接设置排序方向 (不改变排序列, 不触发重排)
        void setSortOrder(r_int8 nOrder) { m_nSortOrder = nOrder; }

        /// 重新排序已有数据 (sortColumn/sortOrder 变更后调用)
        void resortData();

        void updateData(IBaseTableDataQtr qtrData);

        /// 批量替换所有数据: 内部排序一次 O(n log n), 替代逐个 updateData 的 O(n²)
        void reloadData(QList<IBaseTableDataQtr>& datas);

        /// 移出所有数据 (用于对象回收, 调用后 m_datas/m_allDatas 为空)
        QList<IBaseTableDataQtr> takeAllDatas();

        /// 清空所有数据 (用于重新加载/过滤前清理)
        virtual void clearData();

        r_int32 rowCount() const;

        QString getDisplayQString(r_int32 nColumnID, r_int32 nRowIndex) const;
        IBaseTableDataQtr getDataByKey(r_uint64 uHashKey) const;
        IBaseTableDataQtr getDataByKey(const QString& qsKey) const;
        IBaseTableDataQtr getDataByIndex(r_int32 nRowIndex) const;

        /// 双缓冲: 对所有 data 调 snapshotDisplay() (CHpfTable::onRefreshTick 调用)
        void snapshotAllDisplay();

        /// 双缓冲: 对所有 data 开启/关闭双缓冲模式
        void enableAllDualDisplay(bool b);

    protected:

        r_int8                                                          m_nSortOrder;
        r_int32                                                         m_nSortColumn;   // -1=默认排序(按key)
        CHpfDataCompareTraitsQtr                                        m_traits;

        mutable tku::RWMutex                                            m_mutex;
        QList<IBaseTableDataQtr>                                        m_datas;
        QHash<r_uint64, IBaseTableDataQtr>                              m_allDatas;

    private:
        void doAddData(r_uint64 llHashKey, IBaseTableDataQtr qtrData);
        void doUpdateData(r_uint64 llHashKey, IBaseTableDataQtr qtrData);

        r_int32 getInsertIndex(r_uint64 llHashKey, IBaseTableDataQtr qtrData);

        r_int16                                                         m_nRowHeight; // 单行高度
    };
    using CHpfTableModelQtr = QSharedPointer<CHpfTableModel>;
}
#endif // __TKB_LIBRARY_BASETABLE_CHPFTABLEMODEL_H__