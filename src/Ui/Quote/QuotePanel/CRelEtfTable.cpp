#include "CRelEtfTable.h"
#include <UiResource/CThemeDef.h>
#include <utils_ui/commonFunc.h>

// ── CHpfRelEtfData ──

QString CHpfRelEtfData::key()
{
    return m_qsCode;
}

QString CHpfRelEtfData::getDisplayQString(r_int32 nColID) const
{
    switch (nColID)
    {
    case IDC_Etf_Code:         return m_qsCode;
    case IDC_Etf_Name:         return m_qsName;
    case IDC_Etf_LastPrice:    return tkb::formatDouble(m_dLastPrice, tkb::precisionToFlag(m_nPriceDecimals));
    case IDC_Etf_UpDownRate:   return (m_dUpDownRate >= 0 ? "+" : "") + tkb::formatDouble(m_dUpDownRate, tku::FNF_PRECISION_2) + "%";
    case IDC_Etf_Volume:       return m_nVolume > 0 ? QString::number(m_nVolume) : QStringLiteral("--");
    case IDC_Etf_Weight:       return m_dWeight > 0 ? tkb::formatDouble(m_dWeight, tku::FNF_PRECISION_2) + QStringLiteral("%") : QStringLiteral("--");
    case IDC_Etf_NavPerCU:     return m_dNavPerCU > 0 ? tkb::formatDouble(m_dNavPerCU, tku::FNF_PRECISION_4) : QStringLiteral("--");
    case IDC_Etf_FundScale:    return m_dFundScale > 0 ? tkb::formatLargeNumber(m_dFundScale, tku::FNF_SHOW_INVALID) : QStringLiteral("--");
    default: return QString();
    }
}

tkb::EThemeColor CHpfRelEtfData::getTextColor(r_int32 nColID) const
{
    switch (nColID)
    {
    case IDC_Etf_Code:
        return tkb::CLR_PrimaryNormal;
    case IDC_Etf_Name:
        return tkb::CLR_Quote_InstrName;
    case IDC_Etf_LastPrice:
    case IDC_Etf_UpDownRate:
        if (m_dUpDownRate > 0) return tkb::CLR_Price_Up;
        if (m_dUpDownRate < 0) return tkb::CLR_Price_Down;
        return tkb::CLR_Price_Flat;
    default:
        return tkb::CLR_TXT_QuoteNormal;
    }
}

tkb::EAligns CHpfRelEtfData::alignFlag(r_int32 nColID) const
{
    switch (nColID)
    {
    case IDC_Etf_Code:
    case IDC_Etf_Name:
        return tkb::ALN_CENTER | tkb::ALN_VCENTER;
    default:
        return tkb::ALN_RIGHT | tkb::ALN_VCENTER;
    }
}

// ── CHpfRelEtfModel ──

CHpfRelEtfModel::CHpfRelEtfModel()
    : tkb::CHpfTableModel(Qt::AscendingOrder) {}

r_int32 CHpfRelEtfModel::columnCount() const
{
    return _COUNT_IDC_Etf;
}

QString CHpfRelEtfModel::columnHeader(r_int32 nColID) const
{
    switch (nColID)
    {
    case IDC_Etf_Code:         return QStringLiteral("代码");
    case IDC_Etf_Name:         return QStringLiteral("名称");
    case IDC_Etf_LastPrice:    return QStringLiteral("最新价");
    case IDC_Etf_UpDownRate:   return QStringLiteral("涨幅");
    case IDC_Etf_Volume:       return QStringLiteral("持仓数量");
    case IDC_Etf_Weight:       return QStringLiteral("占比");
    case IDC_Etf_NavPerCU:     return QStringLiteral("单位净值");
    case IDC_Etf_FundScale:    return QStringLiteral("基金规模");
    default: return QString();
    }
}

QVariant::Type CHpfRelEtfModel::columnType(r_int32 nColID) const
{
    if (nColID == IDC_Etf_Code || nColID == IDC_Etf_Name || nColID == IDC_Etf_Weight)
        return QVariant::String;
    if (nColID == IDC_Etf_Volume)  return QVariant::Int;
    return QVariant::Double;
}

tkb::EThemeFont CHpfRelEtfModel::columnFont(r_int32 /*nColID*/) const
{
    return tkb::FNT_QuoteTableContent;
}

tkb::EThemeColor CHpfRelEtfModel::getBackgroundColor(r_int32 nRowIndex) const
{
    return (nRowIndex % 2 == 0) ? tkb::CLR_WIDGET_Quote : tkb::CLR_Quote_RowAlt;
}

tkb::EThemeColor CHpfRelEtfModel::getHoverColor() const
{
    return tkb::CLR_Quote_Hover;
}

tkb::EThemeColor CHpfRelEtfModel::getSelectedColor() const
{
    return tkb::CLR_Quote_SelectedRow;
}

tkb::EThemeColor CHpfRelEtfModel::getHeaderBackgroundColor() const
{
    return tkb::CLR_Quote_Strip;
}

r_int32 CHpfRelEtfModel::rowHeight() const
{
    return RELETF_ROW_HEIGHT;
}

bool CHpfRelEtfModel::isCustomSort() const
{
    return true;
}

r_int32 CHpfRelEtfModel::borderWidth() const
{
    return 0;
}

r_int32 CHpfRelEtfModel::rowHeightWithLine() const
{
    return rowHeight();
}

void CHpfRelEtfModel::clearData()
{
    tku::WriteLock lk(m_mutex);
    m_datas.clear();
    m_allDatas.clear();
}
