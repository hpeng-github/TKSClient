#include "CToolsCalendarPage.h"
namespace tkc
{
    CToolsCalendarPage::CToolsCalendarPage(QWidget* parent)
        : CToolsPageBase("tools_page_calendar", "交易日历", parent)
    {
        addHeaderRow({ "日期", "星期", "类型", "说明" });
        addDataRow({ "2026-11-16", "周一", "交易日", "正常交易" });
        addDataRow({ "2026-11-17", "周二", "交易日", "正常交易" });
        addDataRow({ "2026-11-18", "周三", "交易日", "正常交易" });
        addDataRow({ "2026-11-19", "周四", "交易日", "正常交易" });
        addDataRow({ "2026-11-20", "周五", "交易日", "正常交易" });
        addDataRow({ "2026-11-21", "周六", "休市",   "周末休市" });
        addDataRow({ "2026-11-22", "周日", "休市",   "周末休市" });
        addSpacing(1);
    }
}
