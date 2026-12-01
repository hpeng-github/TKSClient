#include "CHomeNewsPage.h"
namespace tkc
{
    CHomeNewsPage::CHomeNewsPage(QWidget* parent)
        : CHomePageBase("home_page_news", "资讯", parent)
    {
        addHeaderRow({ "时间", "来源", "标题", "分类" });
        addDataRow({ "10:30", "财经网", "央行下调存款准备金率0.25个百分点", "宏观" });
        addDataRow({ "09:45", "证券报", "三季报披露完毕 超六成公司盈利增长", "市场" });
        addDataRow({ "09:15", "新华财经", "新能源板块持续走强 多股涨停", "板块" });
        addSpacing(1);
    }
}
