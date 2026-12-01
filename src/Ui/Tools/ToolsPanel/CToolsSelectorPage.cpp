#include "CToolsSelectorPage.h"
namespace tkc
{
    CToolsSelectorPage::CToolsSelectorPage(QWidget* parent)
        : CToolsPageBase("tools_page_selector", "选股器", parent)
    {
        addHeaderRow({ "代码", "名称", "行业", "PE", "PB", "涨跌幅", "入选条件" });
        addDataRow({ "600519", "贵州茅台", "白酒",   "28.5", "9.2",  "+1.25%", "低PE" });
        addDataRow({ "000858", "五粮液",   "白酒",   "22.1", "6.8",  "+0.85%", "低PE" });
        addDataRow({ "601318", "中国平安", "保险",   "8.5",  "1.2",  "+2.10%", "低PB" });
        addDataRow({ "000333", "美的集团", "家电",   "15.3", "3.5",  "-0.32%", "高ROE" });
        addSpacing(1);
    }
}
