/****************************************************************************
 *  @brief  ：市场行情页面
 *  @author  hxp
 *  @date   : 2025.08.01
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKC_UI_QUOTEPANEL_CSTOCKLISTPANEL_H__
#define __TKC_UI_QUOTEPANEL_CSTOCKLISTPANEL_H__

#include <QWidget/BaseWidget/CWidget.h>

namespace tkc
{
    // 前项声明
    class CQuoteSnapshotWidget;

    class DLL_TRANS_QUOTEPANEL CStockListPanel : public tkb::CWidget
    {
    public:
        CStockListPanel(QWidget* parent = nullptr);
        virtual ~CStockListPanel();

    protected:
        virtual void paintEvent(QPaintEvent* e) override;

        void createUi();

    private:
        CQuoteSnapshotWidget*                           m_pQuoteSnapshotWidget;
    }; // class CStockListPanel
} // namespace tkc
#endif // __TKC_UI_QUOTEPANEL_CSTOCKLISTPANEL_H__
