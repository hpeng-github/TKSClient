#include "CInstantQuoteWidget.h"
#include "CInstantQuoteParts.h"
#include <QWidget/BaseWidget/CWidgetList.h>
#include <UiResource/CThemeManager.h>
#include <DataCenter/CQuotePriceCenter.h>
#include <quoter/QuoteFunc.h>
#include <quoter/SecurityCategory.h>
#include <QPointer>
#include <QTimer>
#include <utils/Log/CLogCenter.h>
#include <QDebug>

namespace tkc
{
    class CInstantQuoteWidgetPrivate
    {
    public:
        CInstantQuoteWidgetPrivate(CInstantQuoteWidget* _this)
            : impl(_this)
            , m_pContractBasicWidget(NULL)
            , m_pPriceTierWidget(NULL)
        {

        }

        CInstantQuoteWidget*                        impl;
        CContractBasicWidget*                       m_pContractBasicWidget;
        CPriceTierWidget*                           m_pPriceTierWidget;
    };

    /************************************************************************/
    /* class CInstantQuoteWidget                                            */
    /************************************************************************/
    CInstantQuoteWidget::CInstantQuoteWidget(QWidget* parent /*= nullptr*/)
        : Super("instant_quote_widget")
        , m_uSubscribedKey(0)
        , m_pRefreshTimer(nullptr)
    {
        impl = boost::make_shared<CInstantQuoteWidgetPrivate>(this);

        createUi();

        m_pRefreshTimer = new QTimer(this);
        m_pRefreshTimer->setInterval(1000);
        m_pRefreshTimer->setSingleShot(false);
        connect(m_pRefreshTimer, &QTimer::timeout, this, &CInstantQuoteWidget::onPriceRefreshTick);
    }

    CInstantQuoteWidget::~CInstantQuoteWidget()
    {

    }

    void CInstantQuoteWidget::setInstrument(const tks::CInstrumentDetailPtr& ptrIns, const std::string& strMarket)
    {
        TK_CALLFUNC(impl->m_pContractBasicWidget, setInstrument, ptrIns);
        // 盘口 widget 从 strMarket 创建策略, 内部按品种取价/绘制
        TK_CALLFUNC(impl->m_pPriceTierWidget, setInstrument, ptrIns, strMarket);

        if (ptrIns)
        {
            r_uint64 uKey = tkq::stockHash(ptrIns->m_stock.m_strExchangeID,
                                           ptrIns->m_stock.m_strInstrumentID);
            subscribePrice(uKey, strMarket);
        }
    }

    r_uint64 CInstantQuoteWidget::stockKey() const
    {
        return m_uSubscribedKey;
    }

    void CInstantQuoteWidget::subscribePrice(r_uint64 uKey, const std::string& strMarket)
    {
        m_uSubscribedKey = uKey;
        m_strMarket = strMarket;

        QPointer<CInstantQuoteWidget> pThis(this);

        if (!strMarket.empty() && isFutureMarket(strMarket))
        {
            // 期货: 订阅期货价格变更 (connectFuturePriceChanged 推送全部期货变更, 回调内自行过滤)
            m_priceConn = tkd::CQuotePriceCenter::instance()->connectFuturePriceChanged(
                [pThis](const std::vector<tks::CFutureInstrumentPricePtr>&) {
                    QMetaObject::invokeMethod(pThis.data(), [pThis]() {
                        if (pThis && pThis->isVisible())
                            pThis->refreshPrice();
                    }, Qt::QueuedConnection);
                });
        }
        else
        {
            std::vector<r_uint64> keys = { uKey };
            m_priceConn = tkd::CQuotePriceCenter::instance()->connectPriceChanged(
                keys, [pThis](const std::vector<tks::CStockInstrumentPricePtr>&) {
                    QMetaObject::invokeMethod(pThis.data(), [pThis]() {
                        if (pThis && pThis->isVisible())
                            pThis->refreshPrice();
                    }, Qt::QueuedConnection);
                });
        }

        // 立即刷新一次 (切换合约时即时显示, 不等 1s 定时器)
        refreshPrice();
        onPriceRefreshTick();
    }

    void CInstantQuoteWidget::refreshPrice()
    {
        if (m_uSubscribedKey == 0)
            return;

        // 盘口 widget 委托策略取价, 无需在此分支
        if (!m_strMarket.empty() && isFutureMarket(m_strMarket))
        {
            tks::CFutureInstrumentPricePtr ptrFutPrice =
                tkd::CQuotePriceCenter::instance()->getFuturePrice(m_uSubscribedKey);
            if (impl->m_pContractBasicWidget)
                impl->m_pContractBasicWidget->refreshFuturePrice(ptrFutPrice);
        }
        else
        {
            tks::CStockInstrumentPricePtr ptrPrice =
                tkd::CQuotePriceCenter::instance()->getPrice(m_uSubscribedKey);
            if (impl->m_pContractBasicWidget)
                impl->m_pContractBasicWidget->refreshPrice(ptrPrice);
        }

        // 盘口 widget 自己拉取价格 (策略内部按品种调对应 API)
        if (impl->m_pPriceTierWidget)
            impl->m_pPriceTierWidget->refresh();

        if (m_pRefreshTimer && !m_pRefreshTimer->isActive())
            m_pRefreshTimer->start();
    }

    void CInstantQuoteWidget::onPriceRefreshTick()
    {
        bool bDirty = false;
        if (impl->m_pContractBasicWidget && impl->m_pContractBasicWidget->isDirty())
        {
            impl->m_pContractBasicWidget->clearDirty();
            impl->m_pContractBasicWidget->update();
            bDirty = true;
        }
        if (impl->m_pPriceTierWidget && impl->m_pPriceTierWidget->isDirty())
        {
            impl->m_pPriceTierWidget->clearDirty();
            impl->m_pPriceTierWidget->update();
            bDirty = true;
        }
        if (!bDirty && m_pRefreshTimer)
            m_pRefreshTimer->stop();
    }

    bool CInstantQuoteWidget::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        return Super::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    bool CInstantQuoteWidget::handleButtonClicked(r_int32 nSenderID, r_int32 uIntParam, QString qsParam, void* pParam)
    {
        return true;
    }

    void CInstantQuoteWidget::showEvent(QShowEvent* e)
    {
        // 变为可见时刷新一次 (不可见期间回调被跳过)
        if (m_uSubscribedKey != 0)
            refreshPrice();
        tkb::CWidget::showEvent(e);
    }

    void CInstantQuoteWidget::createUi()
    {
        tkb::CWidgetList* pMainWidgetList = new tkb::CWidgetList(Qt::Vertical, this);
        pMainWidgetList->setSpacing(0);
        // 1px left margin reveals CLR_Quote_Border as left border line
        pMainWidgetList->setMargin(1, 0, 0, 0);
        pMainWidgetList->setBackgroundColor(tkb::CLR_Quote_Border);

        // 合约代码及名称
        impl->m_pContractBasicWidget = new CContractBasicWidget(pMainWidgetList);
        impl->m_pContractBasicWidget->setFixedHeight(76);
        pMainWidgetList->addFixedWidget(impl->m_pContractBasicWidget, tkb::WAC_FILL);

        // 价格档口
        impl->m_pPriceTierWidget = new CPriceTierWidget(pMainWidgetList);
        pMainWidgetList->addStretchWidget(impl->m_pPriceTierWidget, 1, tkb::WAC_FILL);

        setInnerStretchWidget(pMainWidgetList);
    }

}