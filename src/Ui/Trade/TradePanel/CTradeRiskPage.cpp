#include "CTradeRiskPage.h"
#include <QWidget/BaseWidget/CCheckBox.h>
#include <QWidget/BaseWidget/CComboBox.h>

namespace tkc
{
    CTradeRiskPage::CTradeRiskPage(QWidget* parent)
        : CTradePageBase("trade_page_risk", "风控", parent)
    {
        tkb::CComboBox* pMaxPos = new tkb::CComboBox(501, this);
        pMaxPos->addItems({ "5 只", "10 只", "20 只", "不限" });
        pMaxPos->setViewWidth(160);
        addRow("最大持仓数量", pMaxPos);

        tkb::CComboBox* pStopLoss = new tkb::CComboBox(502, this);
        pStopLoss->addItems({ "3%", "5%", "10%", "不设" });
        pStopLoss->setViewWidth(160);
        addRow("单笔止损比例", pStopLoss);

        addRow("自动撤单（超时未成交）", new tkb::CCheckBox(503, this));
        addRow("风险提示弹窗",           new tkb::CCheckBox(504, this));

        addSpacing(1);
    }
}
