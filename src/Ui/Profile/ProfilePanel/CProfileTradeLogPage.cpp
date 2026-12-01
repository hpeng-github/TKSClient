#include "CProfileTradeLogPage.h"
namespace tkc
{
    CProfileTradeLogPage::CProfileTradeLogPage(QWidget* parent)
        : CProfilePageBase("profile_page_tradelog", "交易记录", parent)
    {
        addHeaderRow({ "时间", "代码", "名称", "方向", "价格", "数量", "状态" });
        addDataRow({ "2026-11-15 09:30", "600519", "贵州茅台", "买入", "1680.00", "100",  "已成" });
        addDataRow({ "2026-11-15 10:15", "IF2312", "沪深2312", "买入", "3856.0",  "2",    "已成" });
        addDataRow({ "2026-11-14 14:20", "000001", "平安银行", "卖出", "11.45",   "3000", "已成" });
        addSpacing(1);
    }
}
