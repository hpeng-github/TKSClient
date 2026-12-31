#include "CHpfStockListTableModel.h"

#include <Quote/tks_QuoteStructs.h>
#include <UiResource/CThemeDef.h>
#include <UiResource/CThemeManager.h>
#include <utils_ui/commonFunc.h>

namespace tkc
{
    /************************************************************************/
    /* class CHpfStockListData                                             */
    /************************************************************************/
    CHpfStockListData::CHpfStockListData()
    {
    }

    QString CHpfStockListData::key()
    {
        return m_qsCode;
    }

    QString CHpfStockListData::getDisplayQString(r_int32 nColID) const
    {
        // 价格精度: ETF/指数/债券 = 3位小数, 股票 = 2位小数
        r_int32 nPriceDec = m_pInstrument ? priceDecimals(m_pInstrument->m_stock.m_uSecurityID) : 2;
        tku::EFormatFlag ePriceFlag = static_cast<tku::EFormatFlag>(tku::FNF_SEGMENTED_FOUR | tkb::precisionToFlag(nPriceDec));

        switch (nColID)
        {
        case IDC_Code:         return m_qsCode;
        case IDC_Name:         return m_qsName;
        case IDC_LastPrice:    return tkb::formatDoubleSF(m_dLastPrice.display(), ePriceFlag);
        case IDC_UpDown:       return tkb::formatDoubleSF(m_dUpDown.display(), ePriceFlag);
        case IDC_UpDownRate:   return tkb::formatDoubleSF(m_dUpDownRate.display());
        case IDC_Volume:       return tkb::formatLargeNumber(m_dVolume.display(), tku::FNF_SHOW_INVALID);
        case IDC_Amount:       return tkb::formatLargeNumber(m_dAmount.display(), tku::FNF_SHOW_INVALID);
        case IDC_TotalVolume:  return m_pInstrument ? tkb::formatLargeNumber(m_pInstrument->m_dTotalVolume, tku::FNF_SHOW_INVALID) : QStringLiteral("--");
        case IDC_FloatVolume:  return m_pInstrument ? tkb::formatLargeNumber(m_pInstrument->m_dFloatVolume, tku::FNF_SHOW_INVALID) : QStringLiteral("--");
        case IDC_AvgPrice:     return tkb::formatDoubleSF(m_dAvgPrice.display(), ePriceFlag);
        case IDC_Lowest:       return tkb::formatDoubleSF(m_dLowest.display(), ePriceFlag);
        case IDC_Highest:      return tkb::formatDoubleSF(m_dHighest.display(), ePriceFlag);
        case IDC_PrevClose:    return m_pInstrument ? tkb::formatDoubleSF(m_pInstrument->m_dPrevClosePrice, ePriceFlag) : QStringLiteral("--");
        case IDC_Open:         return tkb::formatDoubleSF(m_dOpen.display(), ePriceFlag);
        case IDC_LimitDown:    return m_pInstrument ? tkb::formatDoubleSF(m_pInstrument->m_dLimitDownPrice, ePriceFlag) : QStringLiteral("--");
        case IDC_LimitUp:      return m_pInstrument ? tkb::formatDoubleSF(m_pInstrument->m_dLimitUpPrice, ePriceFlag) : QStringLiteral("--");
        default:               return QStringLiteral("");
        }
    }

    tkb::EThemeColor CHpfStockListData::getTextColor(r_int32 nColID) const
    {
        switch (nColID)
        {
        case IDC_Code:
            return tkb::CLR_PrimaryNormal;
        case IDC_Name:
            return tkb::CLR_Quote_InstrName;
        case IDC_PrevClose:
        case IDC_TotalVolume:
        case IDC_FloatVolume:
            return tkb::CLR_TXT_QuoteNormal;
        case IDC_LimitUp:
            return tkb::CLR_Price_Up;
        case IDC_LimitDown:
            return tkb::CLR_Price_Down;
        case IDC_LastPrice:
        case IDC_Open:
        case IDC_Highest:
        case IDC_Lowest:
        case IDC_AvgPrice:
        case IDC_UpDown:
        case IDC_UpDownRate:
        case IDC_Volume:
        case IDC_Amount:
        {
            double dPrevClose = m_pInstrument ? m_pInstrument->m_dPrevClosePrice : 0.0;
            if (!tku::isZero(dPrevClose))
            {
                if (tku::isGreater(m_dLastPrice.display(), dPrevClose)) return tkb::CLR_Price_Up;
                if (tku::isLess(m_dLastPrice.display(), dPrevClose))    return tkb::CLR_Price_Down;
            }
            return tkb::CLR_Price_Flat;
        }
        default:
            return tkb::CLR_TXT_Normal;
        }
    }

    tkb::EAligns CHpfStockListData::alignFlag(r_int32 nColID) const
    {
        switch (nColID)
        {
        case IDC_Code:
        case IDC_Name:
            return tkb::ALN_CENTER | tkb::ALN_VCENTER;
        default:
            return tkb::ALN_RIGHT | tkb::ALN_VCENTER;
        }
    }

    /************************************************************************/
    /* class CHpfStockListTableModel                                       */
    /************************************************************************/
    CHpfStockListTableModel::CHpfStockListTableModel()
        : tkb::CHpfTableModel(Qt::AscendingOrder)
    {
    }

    CHpfStockListTableModel::~CHpfStockListTableModel()
    {
    }

    r_int32 CHpfStockListTableModel::columnCount() const
    {
        return _COUNT_IDC;
    }

    QString CHpfStockListTableModel::columnHeader(r_int32 nColID) const
    {
        switch (nColID)
        {
        case IDC_Code:         return QStringLiteral("代码");
        case IDC_Name:         return QStringLiteral("名称");
        case IDC_LastPrice:    return QStringLiteral("最新价");
        case IDC_UpDown:       return QStringLiteral("涨跌");
        case IDC_UpDownRate:   return QStringLiteral("涨跌幅");
        case IDC_Volume:       return QStringLiteral("成交量");
        case IDC_Amount:       return QStringLiteral("成交额");
        case IDC_TotalVolume:  return QStringLiteral("总股本");
        case IDC_FloatVolume:  return QStringLiteral("流通股本");
        case IDC_AvgPrice:     return QStringLiteral("均价");
        case IDC_Lowest:       return QStringLiteral("最低");
        case IDC_Highest:      return QStringLiteral("最高");
        case IDC_PrevClose:    return QStringLiteral("昨收");
        case IDC_Open:         return QStringLiteral("开盘");
        case IDC_LimitDown:    return QStringLiteral("跌停");
        case IDC_LimitUp:      return QStringLiteral("涨停");
        default: return QString();
        }
    }

    QVariant::Type CHpfStockListTableModel::columnType(r_int32 nColID) const
    {
        if (nColID == IDC_LastPrice || nColID == IDC_UpDownRate || nColID == IDC_UpDown ||
            nColID == IDC_Volume || nColID == IDC_Amount ||
            nColID == IDC_TotalVolume || nColID == IDC_FloatVolume ||
            nColID == IDC_AvgPrice || nColID == IDC_Lowest || nColID == IDC_Highest ||
            nColID == IDC_PrevClose || nColID == IDC_Open || nColID == IDC_LimitDown || nColID == IDC_LimitUp)
            return QVariant::Double;
        return QVariant::String;
    }

    tkb::EThemeFont CHpfStockListTableModel::columnFont(r_int32 nColID) const
    {
        return tkb::FNT_QuoteTableContent;
    }

    tkb::EThemeColor CHpfStockListTableModel::getBackgroundColor(r_int32 nRowIndex) const
    {
        return (nRowIndex % 2 == 0) ? tkb::CLR_WIDGET_Quote : tkb::CLR_Quote_RowAlt;
    }

    tkb::EThemeColor CHpfStockListTableModel::getHoverColor() const
    {
        return tkb::CLR_Quote_Hover;
    }

    tkb::EThemeColor CHpfStockListTableModel::getSelectedColor() const
    {
        return tkb::CLR_Quote_SelectedRow;
    }

    tkb::EThemeColor CHpfStockListTableModel::getHeaderBackgroundColor() const
    {
        return tkb::CLR_Quote_Strip;
    }

    bool CHpfStockListTableModel::isCustomSort() const
    {
        return true;
    }

    r_int32 CHpfStockListTableModel::borderWidth() const
    {
        return 0;
    }
}
