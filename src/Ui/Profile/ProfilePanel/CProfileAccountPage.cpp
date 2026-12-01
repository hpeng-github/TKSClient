#include "CProfileAccountPage.h"
#include <UiResource/CThemeManager.h>
namespace tkc
{
    CProfileAccountPage::CProfileAccountPage(QWidget* parent)
        : CProfilePageBase("profile_page_account", "账户信息", parent)
    {
        addCard("总资产",     "¥ 1,028,450.00", TK_CLR(tkb::CLR_TXT_Normal));
        addCard("可用资金",   "¥ 325,680.00",   TK_CLR(tkb::CLR_TXT_Normal));
        addCard("持仓市值",   "¥ 702,770.00",   TK_CLR(tkb::CLR_TXT_Normal));
        addCard("累计盈亏",   "+¥ 128,530.00",  TK_CLR(tkb::CLR_Price_Up));
        addSpacing(1);
    }
}
