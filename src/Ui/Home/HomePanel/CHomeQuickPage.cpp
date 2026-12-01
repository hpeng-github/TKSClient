#include "CHomeQuickPage.h"
namespace tkc
{
    CHomeQuickPage::CHomeQuickPage(QWidget* parent)
        : CHomePageBase("home_page_quick", "快捷入口", parent)
    {
        addHeaderRow({ "名称", "说明", "快捷键" });
        addDataRow({ "行情中心", "查看实时行情", "Ctrl+Q" });
        addDataRow({ "交易终端", "下单交易", "Ctrl+T" });
        addDataRow({ "策略管理", "查看运行策略", "Ctrl+S" });
        addDataRow({ "工具箱",   "回测/选股等", "Ctrl+L" });
        addSpacing(1);
    }
}
