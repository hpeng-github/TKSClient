/****************************************************************************
 *  @brief  ：策略列表表格行数据
 *  @author  hxp
 *  @date   : 2026.12.09
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKC_UI_STRATEGYPANEL_CHPFSTRATEGYDATA_H__
#define __TKC_UI_STRATEGYPANEL_CHPFSTRATEGYDATA_H__

#include <QWidget/BaseTable/CTableStruct.h>
#include <Strategy/StrategyEngine/IStrategyEngine.h>
#include <Strategy/StrategyEngine/CStrategyMeta.h>

#include <QDateTime>
#include <QString>

namespace tkc
{
    enum EStrategyTableColumn
    {
        IDC_Strat_Name = 0,
        IDC_Strat_Status = 1,
        IDC_Strat_LastRun = 2,
        IDC_Strat_Desc = 3,
        _COUNT_IDC_Strat
    };

    class CHpfStrategyData : public tkb::IBaseTableData
    {
    public:
        CHpfStrategyData();

        virtual QString key() override;
        virtual QString getDisplayQString(r_int32 nColID) const override;
        virtual tkb::EThemeColor getTextColor(r_int32 nColID) const override;
        virtual tkb::EAligns alignFlag(r_int32 nColID) const override;

        r_int32             m_nID;
        QString             m_qsName;
        tkc::EStrategyStatus m_eStatus;
        QDateTime           m_dtLastRun;
        QString             m_qsDescription;
    };
    using CHpfStrategyDataQtr = QSharedPointer<CHpfStrategyData>;
}

#endif // __TKC_UI_STRATEGYPANEL_CHPFSTRATEGYDATA_H__
