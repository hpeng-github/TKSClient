#include "CProfileFundFlowPage.h"
namespace tkc
{
    CProfileFundFlowPage::CProfileFundFlowPage(QWidget* parent)
        : CProfilePageBase("profile_page_fundflow", "资金流水", parent)
    {
        addHeaderRow({ "时间", "类型", "金额", "余额", "说明" });
        addDataRow({ "2026-11-15", "转入", "+50,000.00",  "375,680.00", "银证转账" });
        addDataRow({ "2026-11-15", "买入", "-168,050.00", "325,680.00", "贵州茅台100股" });
        addDataRow({ "2026-11-14", "卖出", "+34,350.00",  "493,730.00", "平安银行3000股" });
        addSpacing(1);
    }
}
