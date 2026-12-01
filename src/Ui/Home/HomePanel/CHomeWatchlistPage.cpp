#include "CHomeWatchlistPage.h"
namespace tkc
{
    CHomeWatchlistPage::CHomeWatchlistPage(QWidget* parent)
        : CHomePageBase("home_page_watchlist", "自选股", parent)
    {
        addHeaderRow({ "代码", "名称", "现价", "涨跌幅", "成交量" });
        addDataRow({ "600519", "贵州茅台", "1725.30", "+1.25%", "2.3万手" });
        addDataRow({ "000001", "平安银行", "11.35",   "+0.89%", "15.6万手" });
        addDataRow({ "601318", "中国平安", "48.20",   "+2.10%", "8.5万手" });
        addDataRow({ "000858", "五粮液",   "168.50",  "-0.32%", "3.1万手" });
        addSpacing(1);
    }
}
