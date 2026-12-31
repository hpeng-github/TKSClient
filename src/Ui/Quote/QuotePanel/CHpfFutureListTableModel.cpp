#include "CHpfFutureListTableModel.h"

#include <Quote/tks_QuoteStructs.h>
#include <UiResource/CThemeDef.h>
#include <UiResource/CThemeManager.h>
#include <quoter/SecurityClassifier.h>
#include <utils_ui/commonFunc.h>

namespace tkc
{
    /************************************************************************/
    /* class CHpfFutureListData                                             */
    /************************************************************************/
    CHpfFutureListData::CHpfFutureListData()
    {
    }

    QString CHpfFutureListData::key()
    {
        return m_qsKey;
    }

    void CHpfFutureListData::computeKey()
    {
        r_uint64 nMajorKind = 0;
        if (m_pInstrument)
        {
            nMajorKind = tkq::SecurityType(m_pInstrument->m_stock.m_uSecurityID).majorKind();
            if (nMajorKind == 0)
            {
                tkq::TKSecuClass classId = tkq::classify(m_pInstrument->m_stock.m_strExchangeID,
                                                          m_pInstrument->m_stock.m_strInstrumentID);
                nMajorKind = tkq::SecurityType(classId).majorKind();
            }
        }
        m_qsKey = QString::number(nMajorKind) + QStringLiteral("_") + m_qsCode;
    }

    QString CHpfFutureListData::getDisplayQString(r_int32 nColID) const
    {
        // 期货默认 2 位小数, 部分品种 1 位
        r_int32 nPriceDec = 2;
        if (m_pInstrument)
            nPriceDec = (m_pInstrument->m_nPrecision > 0) ? m_pInstrument->m_nPrecision : 2;
        tku::EFormatFlag ePriceFlag = static_cast<tku::EFormatFlag>(tku::FNF_SEGMENTED_FOUR | tkb::precisionToFlag(nPriceDec));

        switch (nColID)
        {
        case IDC_F_Code:             return m_qsCode;
        case IDC_F_Name:             return m_qsName;
        case IDC_F_LastPrice:        return tkb::formatDoubleSF(m_dLastPrice.display(), ePriceFlag);
        case IDC_F_UpDown:           return tkb::formatDoubleSF(m_dUpDown.display(), ePriceFlag);
        case IDC_F_UpDownRate:       return tkb::formatDoubleSF(m_dUpDownRate.display());
        case IDC_F_Volume:           return tkb::formatLargeNumber(m_dVolume.display(), tku::FNF_SHOW_INVALID);
        case IDC_F_Amount:           return tkb::formatLargeNumber(m_dAmount.display(), tku::FNF_SHOW_INVALID);
        case IDC_F_OpenInterest:     return tkb::formatLargeNumber(m_dOpenInterest.display(), tku::FNF_SHOW_INVALID);
        case IDC_F_Settlement:       return tkb::formatDoubleSF(m_dSettlement.display(), ePriceFlag);
        case IDC_F_PreSettlement:    return tkb::formatDoubleSF(m_dPreSettlement.display(), ePriceFlag);
        case IDC_F_Turnover:         return m_pInstrument ? tkb::formatDoubleSF(m_pInstrument->m_dPrevClosePrice, ePriceFlag) : QStringLiteral("--");
        case IDC_F_LimitUp:          return m_pInstrument ? tkb::formatDoubleSF(m_pInstrument->m_dLimitUpPrice, ePriceFlag) : QStringLiteral("--");
        case IDC_F_LimitDown:        return m_pInstrument ? tkb::formatDoubleSF(m_pInstrument->m_dLimitDownPrice, ePriceFlag) : QStringLiteral("--");
        case IDC_F_VolumeMultiple:   return m_pInstrument ? QString::number(m_pInstrument->m_nVolumeMultiple) : QStringLiteral("--");
        case IDC_F_DeliveryMonth:
        {
            if (!m_pInstrument) return QStringLiteral("--");
            // 交割月: 4位年 + 2位月, 如 202401
            r_int32 nY = m_pInstrument->m_nDeliveryYear;
            r_int32 nM = m_pInstrument->m_nDeliveryMonth;
            if (nY <= 0 || nM <= 0) return QStringLiteral("--");
            return QString::number(nY) + QStringLiteral("-") + QString::number(nM).rightJustified(2, '0');
        }
        default:                     return QStringLiteral("");
        }
    }

    tkb::EThemeColor CHpfFutureListData::getTextColor(r_int32 nColID) const
    {
        switch (nColID)
        {
        case IDC_F_Code:
            return tkb::CLR_PrimaryNormal;
        case IDC_F_Name:
            return tkb::CLR_Quote_InstrName;
        case IDC_F_VolumeMultiple:
        case IDC_F_DeliveryMonth:
        case IDC_F_PreSettlement:
        case IDC_F_Turnover:
            return tkb::CLR_TXT_QuoteNormal;
        case IDC_F_LimitUp:
            return tkb::CLR_Price_Up;
        case IDC_F_LimitDown:
            return tkb::CLR_Price_Down;
        case IDC_F_LastPrice:
        case IDC_F_UpDown:
        case IDC_F_UpDownRate:
        case IDC_F_Volume:
        case IDC_F_Amount:
        case IDC_F_OpenInterest:
        case IDC_F_Settlement:
        {
            // 期货以昨结算为基准着色
            double dBase = 0.0;
            if (m_pInstrument)
                dBase = (m_pInstrument->m_dPreOpenInterest > 0.0) ? m_pInstrument->m_dPreOpenInterest : m_pInstrument->m_dPrevClosePrice;
            if (!tku::isZero(dBase))
            {
                if (tku::isGreater(m_dLastPrice.display(), dBase)) return tkb::CLR_Price_Up;
                if (tku::isLess(m_dLastPrice.display(), dBase))    return tkb::CLR_Price_Down;
            }
            return tkb::CLR_Price_Flat;
        }
        default:
            return tkb::CLR_TXT_Normal;
        }
    }

    tkb::EAligns CHpfFutureListData::alignFlag(r_int32 nColID) const
    {
        switch (nColID)
        {
        case IDC_F_Code:
        case IDC_F_Name:
            return tkb::ALN_CENTER | tkb::ALN_VCENTER;
        default:
            return tkb::ALN_RIGHT | tkb::ALN_VCENTER;
        }
    }

    /************************************************************************/
    /* class CHpfFutureListTableModel                                       */
    /************************************************************************/
    CHpfFutureListTableModel::CHpfFutureListTableModel()
        : tkb::CHpfTableModel(Qt::AscendingOrder)
    {
    }

    CHpfFutureListTableModel::~CHpfFutureListTableModel()
    {
    }

    r_int32 CHpfFutureListTableModel::columnCount() const
    {
        return _COUNT_IDC_F;
    }

    QString CHpfFutureListTableModel::columnHeader(r_int32 nColID) const
    {
        switch (nColID)
        {
        case IDC_F_Code:             return QStringLiteral("代码");
        case IDC_F_Name:             return QStringLiteral("名称");
        case IDC_F_LastPrice:        return QStringLiteral("最新价");
        case IDC_F_UpDown:           return QStringLiteral("涨跌");
        case IDC_F_UpDownRate:       return QStringLiteral("涨跌幅");
        case IDC_F_Volume:           return QStringLiteral("成交量");
        case IDC_F_Amount:           return QStringLiteral("成交额");
        case IDC_F_OpenInterest:     return QStringLiteral("持仓量");
        case IDC_F_Settlement:       return QStringLiteral("结算价");
        case IDC_F_PreSettlement:    return QStringLiteral("昨结算");
        case IDC_F_Turnover:         return QStringLiteral("均价");
        case IDC_F_LimitUp:          return QStringLiteral("涨停");
        case IDC_F_LimitDown:        return QStringLiteral("跌停");
        case IDC_F_VolumeMultiple:   return QStringLiteral("乘数");
        case IDC_F_DeliveryMonth:    return QStringLiteral("交割月");
        default: return QString();
        }
    }

    QVariant::Type CHpfFutureListTableModel::columnType(r_int32 nColID) const
    {
        if (nColID == IDC_F_LastPrice || nColID == IDC_F_UpDown || nColID == IDC_F_UpDownRate ||
            nColID == IDC_F_Volume || nColID == IDC_F_Amount || nColID == IDC_F_OpenInterest ||
            nColID == IDC_F_Settlement || nColID == IDC_F_PreSettlement || nColID == IDC_F_Turnover ||
            nColID == IDC_F_LimitUp || nColID == IDC_F_LimitDown || nColID == IDC_F_VolumeMultiple)
            return QVariant::Double;
        return QVariant::String;
    }

    tkb::EThemeFont CHpfFutureListTableModel::columnFont(r_int32 nColID) const
    {
        return tkb::FNT_QuoteTableContent;
    }

    tkb::EThemeColor CHpfFutureListTableModel::getBackgroundColor(r_int32 nRowIndex) const
    {
        return (nRowIndex % 2 == 0) ? tkb::CLR_WIDGET_Quote : tkb::CLR_Quote_RowAlt;
    }

    tkb::EThemeColor CHpfFutureListTableModel::getHoverColor() const
    {
        return tkb::CLR_Quote_Hover;
    }

    tkb::EThemeColor CHpfFutureListTableModel::getSelectedColor() const
    {
        return tkb::CLR_Quote_SelectedRow;
    }

    tkb::EThemeColor CHpfFutureListTableModel::getHeaderBackgroundColor() const
    {
        return tkb::CLR_Quote_Strip;
    }

    bool CHpfFutureListTableModel::isCustomSort() const
    {
        return true;
    }

    r_int32 CHpfFutureListTableModel::borderWidth() const
    {
        return 0;
    }
}
