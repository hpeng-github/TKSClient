/****************************************************************************
 *  @brief  ：期货列表model (独立于股票, 使用 CFutureInstrumentDetail/Price)
 *  @date   : 2026.12.04
 ****************************************************************************/

#ifndef __TKC_UI_QUOTEPANEL_CHPFFUTURELISTTABLEMODEL_H__
#define __TKC_UI_QUOTEPANEL_CHPFFUTURELISTTABLEMODEL_H__

#include <QWidget/BaseTable/CHpfTableModel.h>
#include <QWidget/BaseTable/DualValue.h>
#include <Quote/tks_QuoteStructs_Def.h>

namespace tkc
{
    // 期货列表列定义 (与股票完全不同)
    enum EFutureListTableColumn
    {
        IDC_F_Code = 0,           // 代码
        IDC_F_Name,               // 名称
        IDC_F_LastPrice,          // 最新价
        IDC_F_UpDown,             // 涨跌
        IDC_F_UpDownRate,         // 涨跌幅
        IDC_F_Volume,             // 成交量
        IDC_F_Amount,             // 成交额
        IDC_F_OpenInterest,       // 持仓量
        IDC_F_Settlement,         // 结算价
        IDC_F_PreSettlement,      // 昨结算
        IDC_F_Turnover,           // 均价
        IDC_F_LimitUp,            // 涨停
        IDC_F_LimitDown,          // 跌停
        IDC_F_VolumeMultiple,     // 合约乘数
        IDC_F_DeliveryMonth,      // 交割月
        _COUNT_IDC_F,
    };

    // 期货列表数据行 (直接持有 CFutureInstrumentDetailPtr)
    class CHpfFutureListData : public tkb::IBaseTableData
    {
    public:
        CHpfFutureListData();

        virtual QString key() override;
        void computeKey();
        virtual QString getDisplayQString(r_int32 nColID) const override;
        virtual tkb::EThemeColor getTextColor(r_int32 nColID) const override;
        virtual tkb::EAligns alignFlag(r_int32 nColID) const override;

        QString                                     m_qsCode;
        QString                                     m_qsName;
        QString                                     m_qsKey;  // 缓存排序键 (避免 sort 时重复计算)
        tks::CFutureInstrumentDetailPtr             m_pInstrument;

        // 双缓冲字段 (实时价格)
        tkb::DualDouble                             m_dLastPrice;
        tkb::DualDouble                             m_dUpDownRate;
        tkb::DualDouble                             m_dUpDown;
        tkb::DualDouble                             m_dVolume;
        tkb::DualDouble                             m_dAmount;
        tkb::DualDouble                             m_dOpenInterest;
        tkb::DualDouble                             m_dSettlement;
        tkb::DualDouble                             m_dPreSettlement;
    };
    using CHpfFutureListDataQtr = QSharedPointer<CHpfFutureListData>;

    class DLL_TRANS_QUOTEPANEL CHpfFutureListTableModel : public tkb::CHpfTableModel
    {
    public:
        CHpfFutureListTableModel();
        virtual ~CHpfFutureListTableModel();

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
    };
} // namespace tkc
#endif // __TKC_UI_QUOTEPANEL_CHPFFUTURELISTTABLEMODEL_H__
