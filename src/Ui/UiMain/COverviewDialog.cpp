#include "stdafx.h"
#include "COverviewDialog.h"

namespace tkc
{
    COverviewDialog::COverviewDialog(QWidget* parent)
        : QDialog(parent)
        , m_pLblTradeDay(nullptr)
        , m_pLblInstrumentCount(nullptr)
        , m_pLblETFCount(nullptr)
        , m_pLblPriceCount(nullptr)
        , m_pLblKLineCount(nullptr)
        , m_pTableStats(nullptr)
    {
        setWindowTitle(QStringLiteral("数据总览"));
        setFixedSize(400, 300);
    }

    COverviewDialog::~COverviewDialog() = default;

    void COverviewDialog::refreshData() {}
}
