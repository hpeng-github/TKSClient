/****************************************************************************
 *  @brief  ：股票列表model
 *  @author  hxp
 *  @date   : 2025.08.04
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKC_UI_QUOTEPANEL_CHPFSTOCKLISTTABLEMODEL_H__
#define __TKC_UI_QUOTEPANEL_CHPFSTOCKLISTTABLEMODEL_H__

#include <QWidget/BaseTable/CHpfTableModel.h>
#include <QWidget/BaseTable/DualValue.h>
#include <Quote/tks_QuoteStructs_Def.h>

namespace tkc
{
    enum EStockListTableColumn
    {
        IDC_Code = 0,
        IDC_Name,
        IDC_LastPrice,
        IDC_UpDown,
        IDC_UpDownRate,
        IDC_Volume,
        IDC_Amount,
        IDC_AvgPrice,
        IDC_Lowest,
        IDC_Highest,
        IDC_PrevClose,
        IDC_Open,
        IDC_LimitDown,
        IDC_LimitUp,
        IDC_TotalVolume,
        IDC_FloatVolume,
        _COUNT_IDC,
    };

    // 前项声明
    class CHpfStockListData : public tkb::IBaseTableData
    {
    public:
        CHpfStockListData();

        virtual QString key() override;
        virtual QString getDisplayQString(r_int32 nColID) const override;
        virtual tkb::EThemeColor getTextColor(r_int32 nColID) const override;
        virtual tkb::EAligns alignFlag(r_int32 nColID) const override;

        QString                             m_qsCode;
        QString                             m_qsName;
        tks::CStockInstrumentDetailPtr           m_pInstrument;

        // 双缓冲字段: 声明即生效, 构造时自动注册到基类, 无需写 snapshotDisplay/enableDualDisplay
        tkb::DualDouble                     m_dLastPrice;
        tkb::DualDouble                     m_dUpDownRate;
        tkb::DualDouble                     m_dUpDown;
        tkb::DualDouble                     m_dOpen;
        tkb::DualDouble                     m_dHighest;
        tkb::DualDouble                     m_dLowest;
        tkb::DualDouble                     m_dAvgPrice;
        tkb::DualDouble                     m_dVolume;
        tkb::DualDouble                     m_dAmount;
    };
    using CHpfStockListDataQtr = QSharedPointer<CHpfStockListData>;


    class DLL_TRANS_QUOTEPANEL CHpfStockListTableModel : public tkb::CHpfTableModel
    {
    public:
        CHpfStockListTableModel();
        virtual ~CHpfStockListTableModel();

        virtual r_int32 columnCount() const override;
        virtual QString columnHeader(r_int32 nColID) const override;
        virtual QVariant::Type columnType(r_int32 nColID) const override;
        virtual tkb::EThemeFont columnFont(r_int32 nColID) const override;
        virtual tkb::EThemeColor getBackgroundColor(r_int32 nRowIndex) const override;
        virtual tkb::EThemeColor getHoverColor() const override;
        virtual tkb::EThemeColor getSelectedColor() const override;
        virtual tkb::EThemeColor getHeaderBackgroundColor() const override;

        virtual bool isCustomSort() const override;
        virtual r_int32 borderWidth() const override;

    protected:


    private:

    }; // class CHpfStockListTableModel
} // namespace tkc
#endif // __TKC_UI_QUOTEPANEL_CHPFSTOCKLISTTABLEMODEL_H__
