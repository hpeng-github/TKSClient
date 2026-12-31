/****************************************************************************
 *  @brief  ：股票/期货行情快照 (按市场类型切换独立表格)
 *  @date   : 2025.08.01
 ****************************************************************************/

#ifndef __TKC_UI_QUOTEPANEL_CQUOTESNAPSHOTWIDGET_H__
#define __TKC_UI_QUOTEPANEL_CQUOTESNAPSHOTWIDGET_H__

#include <QWidget/BaseWidget/CWidget.h>
#include <QWidget/BaseWidget/CStackedWidget.h>
#include <quoter/SecurityCategory.h>

namespace tkc
{
    class CHpfStockListTable;
    class CHpfFutureListTable;

    class DLL_TRANS_QUOTEPANEL CQuoteSnapshotWidget : public tkb::CWidget
    {
    public:
        CQuoteSnapshotWidget(QWidget* parent = nullptr);
        virtual ~CQuoteSnapshotWidget();

        void setCategoryFilter(tkq::TKSecuClass id);
        void setWatchlistMode(bool bWatchlist);
        void setFutureMarket(const QString& exchange, r_int32 nVarietyIndex = -1,
                             const QString& qsSpreadFilter = QString());

    protected:
        virtual void paintEvent(QPaintEvent* e) override;
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;

        void createUi();

    private:
        CHpfStockListTable*                     m_pStockTable;    // 股票表格
        CHpfFutureListTable*                    m_pFutureTable;   // 期货表格
        tkb::CStackedWidget*                    m_pStack;         // 切换容器
    };
} // namespace tkc
#endif // __TKC_UI_QUOTEPANEL_CQUOTESNAPSHOTWIDGET_H__
