/*
 *  关联ETF表格 (包含当前股票的 ETF 列表)
 *  @since：  2026-11-29
 */

#ifndef __TKC_UI_QUOTE_CRELETFTABLE_H__
#define __TKC_UI_QUOTE_CRELETFTABLE_H__

#include <QWidget/BaseTable/CHpfTableModel.h>
#include <QWidget/BaseTable/CTableStruct.h>
#include <QWidget/BaseTable/CTableDef.h>

// 关联ETF表格列定义
enum ERelEtfColumn
{
    IDC_Etf_Code = 0,           // 代码
    IDC_Etf_Name,               // 名称
    IDC_Etf_LastPrice,          // 最新价
    IDC_Etf_UpDownRate,         // 涨幅
    IDC_Etf_Volume,             // 持仓数量
    IDC_Etf_Weight,             // 占比
    IDC_Etf_NavPerCU,           // 单位净值
    IDC_Etf_FundScale,          // 基金规模
    _COUNT_IDC_Etf,
};

static const r_int32 RELETF_ROW_HEIGHT = 24;

// 关联ETF行数据
class CHpfRelEtfData : public tkb::IBaseTableData
{
public:
    QString                 m_qsCode;
    QString                 m_qsName;
    r_uint64                m_uKey;
    string                  m_strMarket;   // 市场代码 (事件传递用)
    double                  m_dLastPrice;
    double                  m_dUpDownRate;
    r_int32                     m_nVolume;
    double                  m_dWeight;
    double                  m_dNavPerCU;    // 单位净值
    double                  m_dFundScale;   // 基金规模(亿元)
    r_int32                     m_nPriceDecimals = 3;  // 价格小数位 (由 priceDecimals() 计算)

    CHpfRelEtfData()
        : m_nVolume(0)
        , m_dWeight(0)
        , m_dNavPerCU(0)
        , m_dFundScale(0)
    {

    }

    QString key() override;
    QString getDisplayQString(r_int32 nColID) const override;
    tkb::EThemeColor getTextColor(r_int32 nColID) const override;
    tkb::EAligns alignFlag(r_int32 nColID) const override;
};

// 关联ETF表格 Model
class CHpfRelEtfModel : public tkb::CHpfTableModel
{
public:
    CHpfRelEtfModel();

    r_int32 columnCount() const override;
    QString columnHeader(r_int32 nColID) const override;
    QVariant::Type columnType(r_int32 nColID) const override;
    tkb::EThemeFont columnFont(r_int32 nColID) const override;
    // 行情表格: 用行情专用色覆盖基类默认的 CLR_TABLE_*
    tkb::EThemeColor getBackgroundColor(r_int32 nRowIndex) const override;
    tkb::EThemeColor getHoverColor() const override;
    tkb::EThemeColor getSelectedColor() const override;
    tkb::EThemeColor getHeaderBackgroundColor() const override;
    r_int32 rowHeight() const override;
    bool isCustomSort() const override;
    r_int32 borderWidth() const override;
    r_int32 rowHeightWithLine() const override;
    void clearData() override;
};

#endif // __TKC_UI_QUOTE_CRELETFTABLE_H__
