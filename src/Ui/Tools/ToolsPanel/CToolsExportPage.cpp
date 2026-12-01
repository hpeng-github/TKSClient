#include "CToolsExportPage.h"
#include <QWidget/BaseWidget/CCheckBox.h>
#include <QWidget/BaseWidget/CComboBox.h>
namespace tkc
{
    CToolsExportPage::CToolsExportPage(QWidget* parent)
        : CToolsPageBase("tools_page_export", "数据导出", parent)
    {
        tkb::CComboBox* pFmt = new tkb::CComboBox(601, this);
        pFmt->addItems({ "CSV", "Excel", "JSON", "TXT" });
        pFmt->setViewWidth(160);
        addRow("导出格式", pFmt);

        tkb::CComboBox* pRange = new tkb::CComboBox(602, this);
        pRange->addItems({ "最近30天", "最近90天", "最近一年", "全部" });
        pRange->setViewWidth(160);
        addRow("数据范围", pRange);

        addRow("包含K线数据", new tkb::CCheckBox(603, this));
        addRow("包含成交记录", new tkb::CCheckBox(604, this));
        addSpacing(1);
    }
}
