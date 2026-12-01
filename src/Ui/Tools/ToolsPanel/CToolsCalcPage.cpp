#include "CToolsCalcPage.h"
namespace tkc
{
    CToolsCalcPage::CToolsCalcPage(QWidget* parent)
        : CToolsPageBase("tools_page_calc", "计算器", parent)
    {
        addCard("手续费（万2.5）", "¥ 25.00", QColor(100, 116, 139));
        addCard("印花税（千1）",   "¥ 100.00", QColor(100, 116, 139));
        addCard("过户费（万0.1）", "¥ 1.00",   QColor(100, 116, 139));
        addCard("合计成本",       "¥ 126.00", QColor(100, 116, 139));
        addSpacing(1);
    }
}
