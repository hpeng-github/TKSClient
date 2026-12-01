#include "CTradePositionPage.h"
#include <UiResource/CThemeManager.h>

namespace tkc
{
    CTradePositionPage::CTradePositionPage(QWidget* parent)
        : CTradePageBase("trade_page_position", "持仓", parent)
    {
        QColor clrUp     = TK_CLR(tkb::CLR_Price_Up);
        QColor clrDown   = TK_CLR(tkb::CLR_Price_Down);
        QColor clrNormal = TK_CLR(tkb::CLR_TXT_Normal);

        // 概览: 横向卡片行
        addCardRow({
            {"持仓数",   "3",              clrNormal},
            {"总市值",   "¥ 702,770.00",   clrNormal},
            {"总盈亏",   "+¥ 8,510.00",    clrUp},
            {"盈亏比例", "+1.23%",         clrUp},
            {"风险度",   "31.2%",          clrNormal},
        });

        // 详情: 持仓明细
        addTable(
            {"代码", "名称", "方向", "数量", "可用", "成本价", "现价", "盈亏", "盈亏%"},
            {
                {"600519", "贵州茅台", "买入", "100",  "100",  "1680.50", "1725.30", "+4,480",  "+2.66%"},
                {"000001", "平安银行", "买入", "5000", "5000", "11.20",   "11.35",   "+750",    "+1.34%"},
                {"IF2312", "沪深2312", "买入", "2",    "2",    "3856.0",  "3872.4",  "+3,280",  "+0.42%"},
            }
        );
    }
}
