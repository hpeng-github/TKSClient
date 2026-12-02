/****************************************************************************
 *  @brief  ：股票列表 - 行情快照
 *  @author  hxp
 *  @date   : 2025.08.01
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKC_UI_QUOTEPANEL_CQUOTESNAPSHOTWIDGET_H__
#define __TKC_UI_QUOTEPANEL_CQUOTESNAPSHOTWIDGET_H__

#include <QWidget/BaseWidget/CWidget.h>
#include <quoter/SecurityCategory.h>

namespace tkc
{
    // 前项声明
    class CHpfStockListTable;

    class DLL_TRANS_QUOTEPANEL CQuoteSnapshotWidget : public tkb::CWidget
    {
    public:
        CQuoteSnapshotWidget(QWidget* parent = nullptr);
        virtual ~CQuoteSnapshotWidget();

        void setCategoryFilter(tkq::TKSecuClass id);
        void setWatchlistMode(bool bWatchlist);
        void setFutureMarket(const QString& exchange, r_int32 nVarietyIndex = -1);  // 期货模式 (假数据)

    protected:
        virtual void paintEvent(QPaintEvent* e) override;

        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;

        void createUi();

    private:
        CHpfStockListTable*                     m_pTable;
    }; // class CQuoteSnapshotWidget
} // namespace tkc
#endif // __TKC_UI_QUOTEPANEL_CQUOTESNAPSHOTWIDGET_H__
