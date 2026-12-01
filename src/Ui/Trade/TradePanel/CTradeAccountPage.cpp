#include "CTradeAccountPage.h"
#include <UiResource/CThemeManager.h>

namespace tkc
{
    CTradeAccountPage::CTradeAccountPage(QWidget* parent)
        : CTradePageBase("trade_page_account", "账户总览", parent)
    {
        QColor clrUp     = TK_CLR(tkb::CLR_Price_Up);
        QColor clrDown   = TK_CLR(tkb::CLR_Price_Down);
        QColor clrNormal = TK_CLR(tkb::CLR_TXT_Normal);

        // 概览: 横向卡片行
        addCardRow({
            {"总资产",     "¥ 1,028,450.00", clrNormal},
            {"可用资金",   "¥ 325,680.00",   clrNormal},
            {"持仓市值",   "¥ 702,770.00",   clrNormal},
            {"今日盈亏",   "+¥ 5,230.00",    clrUp},
            {"冻结资金",   "¥ 0.00",         clrNormal},
        });

        // 详情: 资金变动明细
        addTable(
            {"时间", "类型", "金额", "余额", "备注"},
            {
                {"2026-11-26 10:05", "买入",   "-¥ 56,000.00", "¥ 325,680.00", "600519 贵州茅台 100股"},
                {"2026-11-26 09:35", "卖出",   "+¥ 22,700.00", "¥ 381,680.00", "000001 平安银行 2000股"},
                {"2026-11-25 14:30", "买入",   "-¥ 11,200.00", "¥ 358,980.00", "000001 平安银行 1000股"},
                {"2026-11-25 10:15", "银转证", "+¥ 100,000.00", "¥ 370,180.00", "银行转入"},
                {"2026-11-25 09:30", "开盘",   "¥ 280,450.00", "¥ 270,180.00", "昨日结算"},
                {"2026-11-24 14:50", "卖出",   "+¥ 168,000.00", "¥ 280,450.00", "600036 招商银行 100股"},
                {"2026-11-24 10:20", "买入",   "-¥ 45,000.00", "¥ 112,450.00", "IF2312 沪深2312 1手"},
            }
        );
    }
}
