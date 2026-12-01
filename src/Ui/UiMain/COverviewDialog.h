/****************************************************************************
 *  @brief  ：总览面板 (F12 呼出) — 展示交易日、请求条数、用时等
 *  @date   : 2026-11-19
 ****************************************************************************/

#ifndef __TKC_COVERVIEWDIALOG_H__
#define __TKC_COVERVIEWDIALOG_H__

#include <QtWidgets/QDialog>
#include <QtWidgets/QLabel>
#include <QtWidgets/QTableWidget>

namespace tkc
{
    class DLL_TRANS_UIMAIN COverviewDialog : public QDialog
    {
        Q_OBJECT

    public:
        explicit COverviewDialog(QWidget* parent = nullptr);
        ~COverviewDialog();

        void refreshData();

    private:
        QLabel*         m_pLblTradeDay;
        QLabel*         m_pLblInstrumentCount;
        QLabel*         m_pLblETFCount;
        QLabel*         m_pLblPriceCount;
        QLabel*         m_pLblKLineCount;
        QTableWidget*   m_pTableStats;
    };
}

#endif // __TKC_COVERVIEWDIALOG_H__
