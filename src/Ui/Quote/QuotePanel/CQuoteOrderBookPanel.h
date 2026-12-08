/*
 *  行情面板 - 五档买卖盘
 *  @since：  2026-11-11
 */

#ifndef __TKC_UI_QUOTE_CQUOTEORDERBOOKPANEL_H__
#define __TKC_UI_QUOTE_CQUOTEORDERBOOKPANEL_H__

#include <QWidget/DockWidget/IDockableWidget.h>

namespace tkc
{
    class CInstantQuoteWidget;

    // 前项声明
    class DLL_TRANS_QUOTEPANEL CQuoteOrderBookPanel : public tkb::IDockableWidget
    {
    public:
        CQuoteOrderBookPanel(QWidget* parent = nullptr);
        virtual ~CQuoteOrderBookPanel();

        void setStock(r_uint64 uKey, const std::string& strMarket);

    protected:
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;

        void createUi();

    private:
        CInstantQuoteWidget*                        m_pInstantQuoteWidget;
    }; // class CQuoteOrderBookPanel
} // namespace tkc
#endif // __TKC_UI_QUOTE_CQUOTEORDERBOOKPANEL_H__
