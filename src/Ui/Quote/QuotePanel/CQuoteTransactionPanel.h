/*
 *  行情面板 - 成交明细
 *  @since：  2026-11-11
 */

#ifndef __TKC_UI_QUOTE_CQUOTETRANSACTIONPANEL_H__
#define __TKC_UI_QUOTE_CQUOTETRANSACTIONPANEL_H__

#include <QWidget/DockWidget/IDockableWidget.h>

namespace tkb
{
    class CWidget;
}

namespace tkc
{
    // 前项声明
    class DLL_TRANS_QUOTEPANEL CQuoteTransactionPanel : public tkb::IDockableWidget
    {
    public:
        CQuoteTransactionPanel(QWidget* parent = nullptr);
        virtual ~CQuoteTransactionPanel();

        void setStock(r_uint64 uKey);

    protected:
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;

        void createUi();

    private:
        tkb::CWidget*                               m_pContent;
        r_uint64                                    m_uCurrentKey;
    }; // class CQuoteTransactionPanel
} // namespace tkc
#endif // __TKC_UI_QUOTE_CQUOTETRANSACTIONPANEL_H__
