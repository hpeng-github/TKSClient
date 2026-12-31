#include "CHpfTableModel.h"
#include <utils/Algorithm/SortAlgorithm.hpp>
#include <utils/Func/CMathex.h>
#include <UiResource/CThemeDef.h>

namespace tkb
{
    /************************************************************************/
    /* class CHpfDataCompareTraits                                          */
    /************************************************************************/
    CHpfDataCompareTraits::CHpfDataCompareTraits(CHpfTableModel* pModel)
        : m_pModel(pModel)
    {

    }

    r_int32 CHpfDataCompareTraits::compare(const IBaseTableDataQtr& left, const IBaseTableDataQtr& right) const
    {
        r_int32 nResult = 0;
        if (NULL == left)
        {
            nResult = -1;
        }
        else if (NULL == right)
        {
            nResult = 1;
        }
        else if (NULL != m_pModel)
        {
            if (m_pModel->isCustomSort())
            {
                if (m_pModel->sortColumn() >= 0)
                {
                    // 列排序: columnCompare 返回自然序, 由 traits 统一应用升降序
                    nResult = m_pModel->columnCompare(left, right);
                    if (!m_pModel->isAscendingOrder())
                        nResult = -nResult;
                }
                else
                {
                    nResult = m_pModel->customCompare(left, right);
                }
            }
            else
            {
                r_int32 n = left->m_nAddSeq - right->m_nAddSeq;
                nResult = (m_pModel->isAscendingOrder() ? n : -n);
            }
        }
        return nResult;
    }


    /************************************************************************/
    /* class CHpfTableModel                                                 */
    /************************************************************************/
    CHpfTableModel::CHpfTableModel(r_int8 nSortOrder/* = Qt::DescendingOrder*/)
        : m_nSortOrder(nSortOrder)
        , m_nSortColumn(TABLE_SORT_COLUMN_NONE)
        , m_nRowHeight(TABLE_DEFAULT_ROW_HEIGHT)
    {
        m_traits = QSharedPointer<CHpfDataCompareTraits>::create(this);
    }

    CHpfTableModel::~CHpfTableModel()
    {

    }

    IBaseTableDataQtr CHpfTableModel::getDataByKey(r_uint64 uHashKey) const
    {
        tku::ReadLock lk(m_mutex);
        return tkb::getMapValue(m_allDatas, uHashKey, IBaseTableDataQtr());
    }

    IBaseTableDataQtr CHpfTableModel::getDataByKey(const QString& qsKey) const
    {
        r_uint64 uHashKey = tkb::hash(qsKey);
        return getDataByKey(uHashKey);
    }

    EThemeFont CHpfTableModel::columnFont(r_int32 nColID) const
    {
        return FNT_Normal;
    }

    EThemeColor CHpfTableModel::getBackgroundColor(r_int32 nRowIndex) const
    {
        return CLR_NONE;
    }

    EThemeColor CHpfTableModel::getHoverColor() const
    {
        return CLR_TABLE_HoverRow;
    }

    EThemeColor CHpfTableModel::getSelectedColor() const
    {
        return CLR_TABLE_SelectedBg;
    }

    EThemeColor CHpfTableModel::getHeaderBackgroundColor() const
    {
        return CLR_TABLE_HeaderBg;
    }

    r_int32 CHpfTableModel::rowHeight() const
    {
        return m_nRowHeight;
    }

    r_int32 CHpfTableModel::rowTotalHeight() const
    {
        return borderWidth() + rowHeightWithLine() * rowCount();
    }

    r_int32 CHpfTableModel::borderWidth() const
    {
        return 1;
    }

    r_int32 CHpfTableModel::rowHeightWithLine() const
    {
        return m_nRowHeight + 1;
    }

    r_int32 CHpfTableModel::customCompare(const IBaseTableDataQtr& left, const IBaseTableDataQtr& right) const
    {
        if (!left) return -1;
        if (!right) return 1;

        return QString::compare(left->key(), right->key());
    }

    void CHpfTableModel::clearData()
    {
        tku::WriteLock lk(m_mutex);
        m_datas.clear();
        m_allDatas.clear();
    }

    void CHpfTableModel::reloadData(QList<IBaseTableDataQtr>& datas)
    {
        tku::WriteLock lk(m_mutex);
        // 内部排序一次 O(n log n), 替代逐个 updateData 的 O(n²) 二分插入
        if (m_traits)
        {
            std::sort(datas.begin(), datas.end(),
                [this](const IBaseTableDataQtr& a, const IBaseTableDataQtr& b) {
                    return m_traits->compare(a, b) < 0;
                });
        }
        m_datas = std::move(datas);
        // 重建 hash 索引
        m_allDatas.clear();
        m_allDatas.reserve(m_datas.size());
        for (const IBaseTableDataQtr& d : m_datas)
        {
            if (d)
                m_allDatas[d->hashKey(true)] = d;
        }
    }

    QList<IBaseTableDataQtr> CHpfTableModel::takeAllDatas()
    {
        tku::WriteLock lk(m_mutex);
        QList<IBaseTableDataQtr> result = std::move(m_datas);
        m_allDatas.clear();
        return result;
    }

    void CHpfTableModel::updateData(IBaseTableDataQtr qtrData)
    {
        if (qtrData)
        {
            r_uint64 llHashKey = qtrData->hashKey(true);
            IBaseTableDataQtr qtrRawData = getDataByKey(llHashKey);
            if (qtrRawData)
            {
                doUpdateData(llHashKey, qtrData);
            }
            else
            {
                doAddData(llHashKey, qtrData);
            }
        }
    }

    r_int32 CHpfTableModel::rowCount() const
    {
        tku::ReadLock lk(m_mutex);
        return m_datas.size();
    }

    QString CHpfTableModel::getDisplayQString(r_int32 nColumnID, r_int32 nRowIndex) const
    {
        IBaseTableDataQtr qData = getDataByIndex(nRowIndex);
        return TK_GETFUNC(qData, getDisplayQString, "", nColumnID);
    }

    IBaseTableDataQtr CHpfTableModel::getDataByIndex(r_int32 nRowIndex) const
    {
        tku::ReadLock lk(m_mutex);
        if (m_datas.size() > nRowIndex)
        {
            return m_datas[nRowIndex];
        }
        return IBaseTableDataQtr();
    }

    void CHpfTableModel::snapshotAllDisplay()
    {
        tku::ReadLock lk(m_mutex);
        for (const IBaseTableDataQtr& qData : m_datas)
        {
            if (qData)
                qData->snapshotDisplay();
        }
    }

    void CHpfTableModel::enableAllDualDisplay(bool b)
    {
        tku::ReadLock lk(m_mutex);
        for (const IBaseTableDataQtr& qData : m_datas)
        {
            if (qData)
                qData->enableDualDisplay(b);
        }
    }

    bool CHpfTableModel::isCustomSort() const
    {
        return false;
    }

    bool CHpfTableModel::isAscendingOrder() const
    {
        return Qt::AscendingOrder == m_nSortOrder;
    }

    r_int32 CHpfTableModel::columnCompare(const IBaseTableDataQtr& left, const IBaseTableDataQtr& right) const
    {
        if (!left) return -1;
        if (!right) return 1;

        r_int32 nCol = m_nSortColumn;
        QString qsL = left->getDisplayQString(nCol);
        QString qsR = right->getDisplayQString(nCol);

        // 数值列尝试 double 比较 (去除格式化逗号)
        if (columnType(nCol) == QVariant::Double)
        {
            bool bOkL = false;
            bool bOkR = false;
            double dL = qsL.remove(',').toDouble(&bOkL);
            double dR = qsR.remove(',').toDouble(&bOkR);
            if (bOkL && bOkR)
            {
                if (tku::isLess(dL, dR)) return -1;
                if (tku::isGreater(dL, dR)) return 1;
                return 0;
            }
        }

        return QString::compare(qsL, qsR);
    }

    void CHpfTableModel::setSortColumn(r_int32 nColID)
    {
        if (m_nSortColumn == nColID)
        {
            // 同列三态循环: 降序 → 升序 → 取消排序 → 降序...
            if (m_nSortOrder == TABLE_SORT_DESCENDING)
            {
                m_nSortOrder = TABLE_SORT_ASCENDING;
            }
            else
            {
                // 升序 → 取消排序 (恢复默认)
                m_nSortColumn = TABLE_SORT_COLUMN_NONE;
                m_nSortOrder = TABLE_SORT_DESCENDING;  // 重置, 下次新列先降序
            }
        }
        else
        {
            m_nSortColumn = nColID;
            m_nSortOrder = TABLE_SORT_DESCENDING;  // 新列默认降序
        }
        resortData();
    }

    void CHpfTableModel::resortData()
    {
        tku::WriteLock lk(m_mutex);
        if (m_traits)
        {
            std::sort(m_datas.begin(), m_datas.end(),
                [this](const IBaseTableDataQtr& a, const IBaseTableDataQtr& b) {
                    return m_traits->compare(a, b) < 0;
                });
        }
    }

    void CHpfTableModel::doAddData(r_uint64 llHashKey, IBaseTableDataQtr qtrData)
    {
        tku::WriteLock lk(m_mutex);
        r_int32 idx = getInsertIndex(llHashKey, qtrData);
        if (idx < 0)
            idx = 0;  // 防御: blurResult 极端情况返回 -1
        m_datas.insert(idx, qtrData);
        m_allDatas[llHashKey] = qtrData;
    }

    void CHpfTableModel::doUpdateData(r_uint64 llHashKey, IBaseTableDataQtr qtrData)
    {
        tku::WriteLock lk(m_mutex);

        QHash<r_uint64, IBaseTableDataQtr>::iterator it = m_allDatas.find(llHashKey);
        if (it == m_allDatas.end())
            return;

        IBaseTableDataQtr qtrOldData = it.value();

        // 从 m_datas 中删除旧数据 (用旧数据做二分查找定位)
        r_int32 idx = tku::binarySearch(m_datas, m_datas.size(), qtrOldData, m_traits, tku::BSM_ACCURATE);
        if (idx >= 0)
            m_datas.removeAt(idx);

        // 用新数据重新二分查找插入位置 (key 可能变了, 排序位置可能不同)
        r_int32 newIdx = getInsertIndex(llHashKey, qtrData);
        if (newIdx < 0)
            newIdx = 0;
        m_datas.insert(newIdx, qtrData);

        m_allDatas[llHashKey] = qtrData;
    }

    r_int32 CHpfTableModel::getInsertIndex(r_uint64 llHashKey, IBaseTableDataQtr qtrData)
    {
        return tku::binarySearch(m_datas, m_datas.size(), qtrData, m_traits, tku::BSM_BLUR);
    }

}