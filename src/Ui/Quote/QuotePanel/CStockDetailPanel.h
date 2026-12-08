/****************************************************************************
 *  @brief  ：个股详情主界面
 *  @author  hxp
 *  @date   : 2025.08.01
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKC_UI_QUOTEPANEL_CSTOCKDETAILPANEL_H__
#define __TKC_UI_QUOTEPANEL_CSTOCKDETAILPANEL_H__

#include <QWidget/BaseWidget/CWidget.h>
#include <Quote/tks_QuoteStructs_Def.h>
#include <boost/signals2.hpp>

namespace tkb
{
    class CKLineMainWidget;
}

namespace tkc
{
    // 前项声明
    class CRelevanceWidget;
    class CInstantQuoteWidget;

    class DLL_TRANS_QUOTEPANEL CStockDetailPanel : public tkb::CWidget
    {
    public:
        CStockDetailPanel(QWidget* parent = nullptr);
        virtual ~CStockDetailPanel();

        void setStock(r_uint64 uKey);

    protected:
        void createUi();

    private:
        tkb::CKLineMainWidget*                          m_pKLineMainWidget;
        CRelevanceWidget*                               m_pRelevanceWidget;
        CInstantQuoteWidget*                            m_pInstantQuoteWidget;
        r_uint64                                        m_uCurrentKey;
        boost::signals2::scoped_connection              m_instrumentsConn;
    }; // class CStockDetailPanel
} // namespace tkc
#endif // __TKC_UI_QUOTEPANEL_CSTOCKDETAILPANEL_H__
