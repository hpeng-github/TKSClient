#include "CToolsBacktestPage.h"
#include <UiResource/CThemeManager.h>
namespace tkc
{
    CToolsBacktestPage::CToolsBacktestPage(QWidget* parent)
        : CToolsPageBase("tools_page_backtest", "策略回测", parent)
    {
        addCard("累计收益", "+38.52%", TK_CLR(tkb::CLR_Price_Up));
        addCard("最大回撤", "-12.30%", TK_CLR(tkb::CLR_Price_Down));
        addCard("年化收益", "+22.15%", TK_CLR(tkb::CLR_Price_Up));
        addCard("夏普比率", "1.85",    TK_CLR(tkb::CLR_TXT_Normal));
        addSpacing(1);
    }
}
