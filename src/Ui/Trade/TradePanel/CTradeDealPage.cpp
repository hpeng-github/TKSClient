#include "CTradeDealPage.h"

namespace tkc
{
    CTradeDealPage::CTradeDealPage(QWidget* parent)
        : CTradePageBase("trade_page_deal", "成交", parent)
    {
        addHeaderRow({ "时间", "代码", "名称", "方向", "成交价", "数量", "金额" });
        addDataRow({ "09:30:15", "600519", "贵州茅台", "买入", "1680.50", "100",  "168,050" });
        addDataRow({ "09:31:42", "000001", "平安银行", "买入", "11.18",   "3000", "33,540" });
        addDataRow({ "10:15:03", "IF2312", "沪深2312", "买入", "3856.0",  "2",    "771,200" });

        addSpacing(1);
    }
}
