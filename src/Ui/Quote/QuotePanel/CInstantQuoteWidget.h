/****************************************************************************
 *  @brief  ：右侧即时行情
 *  @author  hxp
 *  @date   : 2025.03.23
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKC_UI_QUOTEPANEL_CINSTANTQUOTEWIDGET_H__
#define __TKC_UI_QUOTEPANEL_CINSTANTQUOTEWIDGET_H__

#include <QWidget/BaseWidget/CWidget.h>
#include <Quote/tks_QuoteStructs_Def.h>
#include <boost/signals2.hpp>

class QTimer;

namespace tkc
{
    TK_CLS_PTR_DECL(CInstantQuoteWidgetPrivate);

    // 前项声明
    class DLL_TRANS_QUOTEPANEL CInstantQuoteWidget : public tkb::CWidget
    {
        TK_CLS_IMPL_DECL(CInstantQuoteWidgetPrivate, tkb::CWidget);

    public:
        CInstantQuoteWidget(QWidget* parent = nullptr);
        virtual ~CInstantQuoteWidget();

        void setInstrument(const tks::CInstrumentDetailPtr& ptrIns);
        r_uint64 stockKey() const;

    protected:
        virtual bool handleEvent(int nEventID, int nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;
        virtual bool handleButtonClicked(int nSenderID, int uIntParam, QString qsParam, void* pParam);

        void createUi();
        void refreshPrice();
        void subscribePrice(r_uint64 uKey);
        void onPriceRefreshTick();

        boost::signals2::scoped_connection m_priceConn;
        r_uint64 m_uSubscribedKey = 0;
        QTimer* m_pRefreshTimer = nullptr;

    }; // class CInstantQuoteWidget
} // namespace tkc
#endif // __TKC_UI_QUOTEPANEL_CINSTANTQUOTEWIDGET_H__
