#include "CComponentTable.h"
#include <DataCenter/CInstrumentCenter.h>
#include <UiResource/CThemeDef.h>
#include <utils_ui/commonFunc.h>

// ── CHpfComponentData ──

QString CHpfComponentData::key()
{
    return m_qsCode;
}

QString CHpfComponentData::getDisplayQString(r_int32 nColID) const
{
    switch (nColID)
    {
    case IDC_Comp_Code:        return m_qsCode;
    case IDC_Comp_Name:        return m_qsName;
    case IDC_Comp_LastPrice:   return tkb::formatDouble(m_dLastPrice, tkb::precisionToFlag(m_nPriceDecimals));
    case IDC_Comp_UpDownRate:  return (m_dUpDownRate >= 0 ? "+" : "") + tkb::formatDouble(m_dUpDownRate, tku::FNF_PRECISION_2) + "%";
    case IDC_Comp_Volume:      return m_nVolume > 0 ? QString::number(m_nVolume) : QStringLiteral("--");
    case IDC_Comp_CashSubFlag: {
        using CSF = tkd::CInstrumentCenter::ECashSubFlag;
        switch (m_nCashSubFlag) {
        case CSF::CASH_SUB_FORBID:         return QStringLiteral("禁止现金");
        case CSF::CASH_SUB_ENABLE:         return QStringLiteral("允许现金");
        case CSF::CASH_SUB_REQUIRED:       return QStringLiteral("必须现金");
        case CSF::CASH_SUB_NO_SH_FILL:     return QStringLiteral("非沪退补");
        case CSF::CASH_SUB_NO_SH_REQ:      return QStringLiteral("非沪必须");
        case CSF::CASH_SUB_NO_SH_SZ_FILL:  return QStringLiteral("非沪深退补");
        case CSF::CASH_SUB_NO_SH_SZ_REQ:   return QStringLiteral("非沪深必须");
        case CSF::CASH_SUB_HK_FILL:        return QStringLiteral("港市退补");
        case CSF::CASH_SUB_HK_REQ:         return QStringLiteral("港市必须");
        default:                           return QStringLiteral("--");
        }
    }
    case IDC_Comp_Weight:      return m_dWeight > 0 ? tkb::formatDouble(m_dWeight, tku::FNF_PRECISION_2) + QStringLiteral("%") : QStringLiteral("--");
    default: return QString();
    }
}

tkb::EThemeColor CHpfComponentData::getTextColor(r_int32 nColID) const
{
    switch (nColID)
    {
    case IDC_Comp_Code:
        return tkb::CLR_PrimaryNormal;
    case IDC_Comp_Name:
        return tkb::CLR_Quote_InstrName;
    case IDC_Comp_LastPrice:
    case IDC_Comp_UpDownRate:
        if (m_dUpDownRate > 0) return tkb::CLR_Price_Up;
        if (m_dUpDownRate < 0) return tkb::CLR_Price_Down;
        return tkb::CLR_Price_Flat;
    default:
        return tkb::CLR_TXT_QuoteNormal;
    }
}

tkb::EAligns CHpfComponentData::alignFlag(r_int32 nColID) const
{
    switch (nColID)
    {
    case IDC_Comp_Code:
    case IDC_Comp_Name:
        return tkb::ALN_CENTER | tkb::ALN_VCENTER;
    default:
        return tkb::ALN_RIGHT | tkb::ALN_VCENTER;
    }
}

// ── CHpfComponentModel ──

CHpfComponentModel::CHpfComponentModel()
    : tkb::CHpfTableModel(Qt::AscendingOrder) {}

r_int32 CHpfComponentModel::columnCount() const
{
    return _COUNT_IDC_Comp;
}

QString CHpfComponentModel::columnHeader(r_int32 nColID) const
{
    switch (nColID)
    {
    case IDC_Comp_Code:        return QStringLiteral("代码");
    case IDC_Comp_Name:        return QStringLiteral("名称");
    case IDC_Comp_LastPrice:   return QStringLiteral("最新价");
    case IDC_Comp_UpDownRate:  return QStringLiteral("涨幅");
    case IDC_Comp_Volume:      return QStringLiteral("数量");
    case IDC_Comp_CashSubFlag: return QStringLiteral("现金替代");
    case IDC_Comp_Weight:      return QStringLiteral("占比");
    default: return QString();
    }
}

QVariant::Type CHpfComponentModel::columnType(r_int32 nColID) const
{
    if (nColID == IDC_Comp_Code || nColID == IDC_Comp_Name || nColID == IDC_Comp_CashSubFlag)
        return QVariant::String;
    if (nColID == IDC_Comp_Volume)  return QVariant::Int;
    return QVariant::Double;
}

tkb::EThemeFont CHpfComponentModel::columnFont(r_int32 /*nColID*/) const
{
    return tkb::FNT_QuoteTableContent;
}

tkb::EThemeColor CHpfComponentModel::getBackgroundColor(r_int32 nRowIndex) const
{
    return (nRowIndex % 2 == 0) ? tkb::CLR_WIDGET_Quote : tkb::CLR_Quote_RowAlt;
}

tkb::EThemeColor CHpfComponentModel::getHoverColor() const
{
    return tkb::CLR_Quote_Hover;
}

tkb::EThemeColor CHpfComponentModel::getSelectedColor() const
{
    return tkb::CLR_Quote_SelectedRow;
}

tkb::EThemeColor CHpfComponentModel::getHeaderBackgroundColor() const
{
    return tkb::CLR_Quote_Strip;
}

r_int32 CHpfComponentModel::rowHeight() const
{
    return COMPONENT_ROW_HEIGHT;
}

bool CHpfComponentModel::isCustomSort() const
{
    return true;
}

r_int32 CHpfComponentModel::borderWidth() const
{
    return 0;
}

r_int32 CHpfComponentModel::rowHeightWithLine() const
{
    return rowHeight();
}

void CHpfComponentModel::clearData()
{
    tku::WriteLock lk(m_mutex);
    m_datas.clear();
    m_allDatas.clear();
}
