/****************************************************************************
 *  @brief  ：表格通用结构
 *  @author  hxp
 *  @date   : 2025.07.24
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKB_LIBRARY_BASETABLE_CTABLESTRUCT_H__
#define __TKB_LIBRARY_BASETABLE_CTABLESTRUCT_H__

#include "CTableDef.h"
#include "utils_ui/commonDef.h"
#include <QWidget/BaseTable/DualValue.h>

namespace tkb
{
    // 前先声明
    enum EThemeColor;

    class DLL_TRANS_BASETABLE IBaseTableData
    {
    public:
        IBaseTableData();
        virtual ~IBaseTableData();

        virtual QString key();
        virtual QString getDisplayQString(r_int32 nColID) const = 0;
        virtual EThemeColor getTextColor(r_int32 nColID) const = 0;

        virtual EAligns alignFlag(r_int32 nColID) const;

        /// 双缓冲: 将所有 DualValue 字段 live→display (onRefreshTick 调用)
        /// 子类无需 override, DualValue 成员构造时已自动注册
        virtual void snapshotDisplay();

        /// 双缓冲: 开启/关闭所有 DualValue 字段的双缓冲模式
        /// 子类无需 override, DualValue 成员构造时已自动注册
        virtual void enableDualDisplay(bool b);

        r_uint64 hashKey(bool bGenerate);

        r_int32                         m_nAddSeq; // 数据添加时的顺序
        r_uint64                        m_uHashKey;

    protected:
        // DualValue 成员构造时自动注册到此列表 (通过 thread_local 指针)
        std::vector<IDualValueBase*>    m_dualFields;
    };
    using IBaseTableDataQtr = QSharedPointer<IBaseTableData>;
}
#endif // __TKB_LIBRARY_BASETABLE_CTABLESTRUCT_H__
