#include "CQuoteOrderBookPanel.h"
#include "CInstantQuoteWidget.h"
#include <DataCenter/CInstrumentCenter.h>
#include <Quote/tks_QuoteStructs.h>
#include <quoter/QuoteFunc.h>

namespace tkc
{
    /************************************************************************/
    /* class CQuoteOrderBookPanel                                          */
    /************************************************************************/
    CQuoteOrderBookPanel::CQuoteOrderBookPanel(QWidget* parent /*= nullptr*/)
        : tkb::IDockableWidget("五档行情", parent)
        , m_pInstantQuoteWidget(nullptr)
    {
        createUi();
    }

    CQuoteOrderBookPanel::~CQuoteOrderBookPanel()
    {
    }

    void CQuoteOrderBookPanel::setStock(r_uint64 uKey, const std::string& strMarket)
    {
        if (!m_pInstantQuoteWidget)
            return;

        // 从 market 明确判断合约类型, 直接调对应的查询方法 (不试错)
        tks::CInstrumentDetailPtr ptrIns;
        if (isFutureMarket(strMarket))
            ptrIns = tkd::CInstrumentCenter::instance()->getFutureInstrument(uKey);
        else
            ptrIns = tkd::CInstrumentCenter::instance()->getInstrument(uKey);

        if (ptrIns)
            m_pInstantQuoteWidget->setInstrument(ptrIns, strMarket);
    }

    bool CQuoteOrderBookPanel::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        return tkb::IDockableWidget::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    void CQuoteOrderBookPanel::createUi()
    {
        // 复用已有的即时行情组件（内含 CContractBasicWidget + CPriceTierWidget）
        m_pInstantQuoteWidget = new CInstantQuoteWidget(this);
        setWidget(m_pInstantQuoteWidget);
    }

}
