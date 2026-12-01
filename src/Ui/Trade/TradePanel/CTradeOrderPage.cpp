#include "CTradeOrderPage.h"

namespace tkc
{
    CTradeOrderPage::CTradeOrderPage(QWidget* parent)
        : CTradePageBase("trade_page_order", "委托", parent)
    {
        addHeaderRow({ "时间", "代码", "名称", "方向", "价格", "数量", "状态" });
        addDataRow({ "09:30:15", "600519", "贵州茅台", "买入", "1680.00", "100",  "已成" });
        addDataRow({ "09:31:42", "000001", "平安银行", "买入", "11.18",   "5000", "部分成" });
        addDataRow({ "10:15:03", "IF2312", "沪深2312", "买入", "3856.0",  "2",    "已成" });

        addSpacing(1);
    }
}
