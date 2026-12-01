#include "CProfileNoticePage.h"
namespace tkc
{
    CProfileNoticePage::CProfileNoticePage(QWidget* parent)
        : CProfilePageBase("profile_page_notice", "消息通知", parent)
    {
        addHeaderRow({ "时间", "类型", "标题", "状态" });
        addDataRow({ "2026-11-15 10:30", "系统", "风险提示：持仓集中度偏高", "未读" });
        addDataRow({ "2026-11-15 09:00", "交易", "委托已成：贵州茅台100股@1680.00", "已读" });
        addDataRow({ "2026-11-14 15:00", "公告", "贵州茅台发布三季报", "已读" });
        addSpacing(1);
    }
}
