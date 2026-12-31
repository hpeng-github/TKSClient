/****************************************************************************
 *  @brief  ：总览面板 (F12 呼出) — 展示交易日、请求条数、用时等
 *  @date   : 2026-11-19
 ****************************************************************************/

#ifndef __TKC_COVERVIEWDIALOG_H__
#define __TKC_COVERVIEWDIALOG_H__

#include <QWidget/BaseDialog/IBaseDialog.h>
#include <QWidget/BaseWidget/CLabel.h>
#include <QWidget/BaseWidget/CTableWidget.h>

namespace tkc
{
    class DLL_TRANS_UIMAIN COverviewDialog : public tkb::IBaseDialog
    {
        Q_OBJECT

    public:
        explicit COverviewDialog(QWidget* parent = nullptr);
        ~COverviewDialog();

        void refreshData();

    private:
        tkb::CLabel*     m_pLblTradeDay;
        tkb::CLabel*     m_pLblInstrumentCount;
        tkb::CLabel*     m_pLblETFCount;
        tkb::CLabel*     m_pLblPriceCount;
        tkb::CLabel*     m_pLblKLineCount;
        tkb::CTableWidget*   m_pTableStats;
    };
}

#endif // __TKC_COVERVIEWDIALOG_H__
