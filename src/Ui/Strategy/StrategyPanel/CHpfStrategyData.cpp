#include "CHpfStrategyData.h"

#include <UiResource/CThemeDef.h>
#include <UiResource/CThemeManager.h>

namespace tkc
{
    /************************************************************************/
    /* class CHpfStrategyData                                              */
    /************************************************************************/
    CHpfStrategyData::CHpfStrategyData()
        : m_nID(0)
        , m_eStatus(STRATEGY_STOPPED)
    {
    }

    QString CHpfStrategyData::key()
    {
        return QString::number(m_nID);
    }

    QString CHpfStrategyData::getDisplayQString(r_int32 nColID) const
    {
        switch (nColID)
        {
        case IDC_Strat_Name:    return m_qsName;
        case IDC_Strat_Status:
        {
            switch (m_eStatus)
            {
            case STRATEGY_RUNNING: return QStringLiteral("运行中");
            case STRATEGY_ERROR:   return QStringLiteral("错误");
            case STRATEGY_STOPPED:
            default:               return QStringLiteral("已停止");
            }
        }
        case IDC_Strat_LastRun:
        {
            if (m_dtLastRun.isValid())
                return m_dtLastRun.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
            return QStringLiteral("--");
        }
        case IDC_Strat_Desc:    return m_qsDescription;
        default:                return QStringLiteral("");
        }
    }

    tkb::EThemeColor CHpfStrategyData::getTextColor(r_int32 nColID) const
    {
        switch (nColID)
        {
        case IDC_Strat_Status:
        {
            switch (m_eStatus)
            {
            case STRATEGY_RUNNING: return tkb::CLR_Price_Up;
            case STRATEGY_ERROR:   return tkb::CLR_Price_Down;
            case STRATEGY_STOPPED:
            default:               return tkb::CLR_TXT_Normal;
            }
        }
        case IDC_Strat_Name:    return tkb::CLR_PrimaryNormal;
        default:                return tkb::CLR_TXT_Normal;
        }
    }

    tkb::EAligns CHpfStrategyData::alignFlag(r_int32 nColID) const
    {
        switch (nColID)
        {
        case IDC_Strat_Name:
        case IDC_Strat_Status:
            return tkb::ALN_CENTER | tkb::ALN_VCENTER;
        default:
            return tkb::ALN_LEFT | tkb::ALN_VCENTER;
        }
    }
}
