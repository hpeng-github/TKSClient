#include "CToolsNotePage.h"
namespace tkc
{
    CToolsNotePage::CToolsNotePage(QWidget* parent)
        : CToolsPageBase("tools_page_note", "笔记", parent)
    {
        addHeaderRow({ "时间", "标题", "分类", "摘要" });
        addDataRow({ "2026-11-15", "茅台三季报分析", "研报", "营收同比增长15.9%，净利润增长13.6%" });
        addDataRow({ "2026-11-14", "大盘复盘",      "复盘", "沪指收涨0.52%，成交量放大" });
        addDataRow({ "2026-11-13", "交易计划",      "计划", "关注新能源板块，防守仓位5成" });
        addSpacing(1);
    }
}
