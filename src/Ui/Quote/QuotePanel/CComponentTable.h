/*
 *  成分股表格 (ETF 成分股列表)
 *  @since：  2026-11-29
 */

#ifndef __TKC_UI_QUOTE_CCOMPONENTTABLE_H__
#define __TKC_UI_QUOTE_CCOMPONENTTABLE_H__

#include <QWidget/BaseTable/CHpfTableModel.h>
#include <QWidget/BaseTable/CTableStruct.h>
#include <QWidget/BaseTable/CTableDef.h>

// 成分股表格列定义
enum EComponentColumn
{
    IDC_Comp_Code = 0,          // 代码
    IDC_Comp_Name,              // 名称
    IDC_Comp_LastPrice,         // 最新价
    IDC_Comp_UpDownRate,        // 涨幅
    IDC_Comp_Volume,            // 成分股数量
    IDC_Comp_CashSubFlag,       // 现金替代
    IDC_Comp_Weight,            // 占ETF比重
    _COUNT_IDC_Comp,
};

static const r_int32 COMPONENT_ROW_HEIGHT = 24;

// 成分股行数据
class CHpfComponentData : public tkb::IBaseTableData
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
    r_int32                     m_nCashSubFlag;  // 现金替代标志 (-1=未知, 0=必须现金替代, 1=可以现金替代, 2=禁止现金替代)
    r_int32                     m_nPriceDecimals = 2;  // 价格小数位 (由 priceDecimals() 计算)

    CHpfComponentData()
        : m_nVolume(0)
        , m_dWeight(0)
        , m_nCashSubFlag(-1)
    {

    }

    QString key() override;
    QString getDisplayQString(r_int32 nColID) const override;
    tkb::EThemeColor getTextColor(r_int32 nColID) const override;
    tkb::EAligns alignFlag(r_int32 nColID) const override;
};

// 成分股表格 Model
class CHpfComponentModel : public tkb::CHpfTableModel
{
public:
    CHpfComponentModel();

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

#endif // __TKC_UI_QUOTE_CCOMPONENTTABLE_H__
