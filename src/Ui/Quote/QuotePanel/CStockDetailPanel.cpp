#include "CStockDetailPanel.h"
#include "CRelevanceWidget.h"
#include "CInstantQuoteWidget.h"
#include <UiResource/CThemeManager.h>
#include <Quote/tks_QuoteStructs.h>
#include <DataCenter/CInstrumentCenter.h>
#include <QWidget/CustomWidget/CSplitContainer.h>
#include <QWidget/CustomWidget/CGeneralTabControl.h>
#include <QWidget/CustomWidget/CDraggableContainer.h>
#include <QWidget/KLineWidget/CKLineMainWidget.h>
#include <QPointer>

namespace tkc
{
    enum EQuotePanelManager
    {
        ID_CONTAINER_MAIN_LEFT = 0,
        ID_CONTAINER_MAIN_RIGHT,
        ID_CONTAINER_RIGHT_LEFT,
    };

    /************************************************************************/
    /* class CStockDetailPanel                                              */
    /************************************************************************/
    CStockDetailPanel::CStockDetailPanel(QWidget* parent /*= nullptr*/)
        : tkb::CWidget("stock_detail_panel", parent)
        , m_pKLineMainWidget(nullptr)
        , m_pRelevanceWidget(nullptr)
        , m_pInstantQuoteWidget(nullptr)
        , m_uCurrentKey(0)
    {
        createUi();

        // 合约列表变更时 (初始异步加载完成/交易日切换重载后), 重新刷新所有子组件
        QPointer<CStockDetailPanel> pThis(this);
        m_instrumentsConn = tkd::CInstrumentCenter::instance()->connectInstrumentsChanged([pThis]() {
            if (!pThis)
                return;
            QMetaObject::invokeMethod(pThis.data(), [pThis]() {
                if (pThis && pThis->m_uCurrentKey != 0)
                    pThis->setStock(pThis->m_uCurrentKey);
            }, Qt::QueuedConnection);
        });
    }

    CStockDetailPanel::~CStockDetailPanel()
    {

    }

    void CStockDetailPanel::setStock(r_uint64 uKey)
    {
        m_uCurrentKey = uKey;
        // 股票详情面板只处理股票合约
        tks::CStockInstrumentDetailPtr ptrIns = tkd::CInstrumentCenter::instance()->getInstrument(uKey);
        TK_CALLFUNC(m_pKLineMainWidget, setInstrument, ptrIns);
        TK_CALLFUNC(m_pRelevanceWidget, setInstrument, ptrIns);
        // 盘口需要 market 字符串来创建策略 (股票详情固定为股票市场)
        if (ptrIns)
            TK_CALLFUNC(m_pInstantQuoteWidget, setInstrument, ptrIns, ptrIns->m_stock.m_strExchangeID);
    }

    void CStockDetailPanel::createUi()
    {
        /**************************************************
         布局示意图
         ----------------------
         |   |            |   |        ①.自选股、浏览记录
         |   |     ②      |   |        ②.K线图
         | ① |            | ④ |        ③.股票关联信息
         |   |------------|   |        ④.即时行情
         |   |     ③      |   |
         ----------------------
        ***************************************************/

        tkb::CDraggableContainer* pMainLeftContainer = new tkb::CDraggableContainer(Qt::Horizontal, this);

        // ①.自选股
        tkb::CGeneralTabControl* pLeftTabCtl = new tkb::CGeneralTabControl(pMainLeftContainer);
        pLeftTabCtl->setFixedWidth(230);
        pLeftTabCtl->setBackgroundColor(tkb::CLR_WIDGET_Quote);
        tkb::CGeneralTabPage* pWatchList = pLeftTabCtl->createPage("自选股", nullptr, 35, 3);
        tkb::CGeneralTabPage* pViewedList = pLeftTabCtl->createPage("最近浏览", nullptr, 35, 3);

        pMainLeftContainer->addFixedWidget(pLeftTabCtl, tkb::WAC_FILL);

        tkb::CSplitContainer* pMainRightContainer = new tkb::CSplitContainer(ID_CONTAINER_MAIN_RIGHT, Qt::Horizontal, tkb::CSplitter::AFTER, pMainLeftContainer);
        {
            tkb::CSplitContainer* pRightLeftContainer = new tkb::CSplitContainer(ID_CONTAINER_RIGHT_LEFT, Qt::Vertical, tkb::CSplitter::AFTER, pMainRightContainer);
            // ②.K线图
            m_pKLineMainWidget = new tkb::CKLineMainWidget(pRightLeftContainer);
            m_pKLineMainWidget->setBackgroundColor(tkb::CLR_WIDGET_Quote);

            // ③.股票关联信息
            m_pRelevanceWidget = new CRelevanceWidget(pRightLeftContainer);
            m_pRelevanceWidget->setBackgroundColor(tkb::CLR_WIDGET_Quote);
            pRightLeftContainer->addWigets(m_pKLineMainWidget, m_pRelevanceWidget, 30);

            // ④.即时行情
            m_pInstantQuoteWidget = new CInstantQuoteWidget(pMainRightContainer);
            m_pInstantQuoteWidget->setBackgroundColor(tkb::CLR_WIDGET_Quote);
            pMainRightContainer->addWigets(pRightLeftContainer, m_pInstantQuoteWidget);
        }

        pMainLeftContainer->addStretchWidget(pMainRightContainer, 1, tkb::WAC_FILL);
        setInnerStretchWidget(pMainLeftContainer);
    }

}