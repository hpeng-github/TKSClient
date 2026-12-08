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

        void setInstrument(const tks::CInstrumentDetailPtr& ptrIns, const std::string& strMarket);
        r_uint64 stockKey() const;

    protected:
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;
        virtual bool handleButtonClicked(r_int32 nSenderID, r_int32 uIntParam, QString qsParam, void* pParam);
        virtual void showEvent(QShowEvent* e) override;

        void createUi();
        void refreshPrice();
        void subscribePrice(r_uint64 uKey, const std::string& strMarket);
        void onPriceRefreshTick();

        boost::signals2::scoped_connection m_priceConn;
        r_uint64 m_uSubscribedKey;
        std::string m_strMarket;        // 当前合约市场 (决定订阅方式)
        QTimer* m_pRefreshTimer;

    }; // class CInstantQuoteWidget
} // namespace tkc
#endif // __TKC_UI_QUOTEPANEL_CINSTANTQUOTEWIDGET_H__
