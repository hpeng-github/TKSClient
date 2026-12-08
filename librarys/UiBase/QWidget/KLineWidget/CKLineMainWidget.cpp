#include "CKLineMainWidget.h"
#include "CKLineWidget.h"
#include "CTimeLineWidget.h"
#include "CKLineSwitcherWidget.h"
#include "CKLineDef.h"
#include "CTradingSession.h"
#include <QWidget/BaseWidget/CPushButton.h>
#include <QWidget/BaseWidget/CWidgetList.h>
#include <QWidget/BaseWidget/CLabel.h>
#include <quoter/QuoteFunc.h>
#include <DataCenter/CInstrumentCenter.h>
#include <QWheelEvent>

namespace tkb
{
    /************************************************************************/
    /* class CKLineMainWidget                                               */
    /************************************************************************/
    class CKLineMainWidgetPrivate
    {
    public:
        CKLineMainWidgetPrivate(CKLineMainWidget* _this)
            : impl(_this)
            , m_pKLineWidget(nullptr)
            , m_pTimeLineWidget(nullptr)
            , m_pKLineIndexWidget(nullptr)
            , m_pPeriodWidget(nullptr)
            , m_uStockKey(0)
            , m_nKLineMode(KLINE_MODE_TIMESHARE)  // 默认分时
            , m_nVisibleBars(0)
        {

        }
        
        CKLineMainWidget*                               impl;
        CKLineWidget*                                   m_pKLineWidget;
        CTimeLineWidget*                                m_pTimeLineWidget;
        CKLineSwitcherWidget*                           m_pKLineIndexWidget;
        tkb::CWidget*                                  m_pPeriodWidget;
        r_uint64                                        m_uStockKey;
        string                                          m_strMarket;     // 当前合约市场代码
        string                                          m_strCode;       // 当前合约代码
        EKLineMode                                      m_nKLineMode;
        r_int32                                             m_nVisibleBars;
        boost::signals2::connection                     m_dailyKLineConn;
    };


    /************************************************************************/
    /* class CKLineMainWidget                                               */
    /************************************************************************/
    CKLineMainWidget::CKLineMainWidget(QWidget* parent /*= nullptr*/)
        : Super("kline_main_widget", parent)
    {
        impl = boost::make_shared<CKLineMainWidgetPrivate>(this);

        createUi();

        // 日线数据到达时同步时间轴可见范围
        impl->m_dailyKLineConn = tkd::CInstrumentCenter::instance()->connectDailyKLineChanged(
            [this](r_uint64 uKey) {
                if (uKey != impl->m_uStockKey) return;
                if (KLINE_MODE_TIMESHARE != impl->m_nKLineMode)
                {
                    r_int32 nTotal = tkd::CInstrumentCenter::instance()->getKLineCount(impl->m_uStockKey);
                    if (nTotal > 0)
                    {
                        QMetaObject::invokeMethod(this, [this, nTotal]() {
                            if (impl->m_nVisibleBars > 0 && impl->m_nVisibleBars < nTotal)
                                TK_CALLFUNC(impl->m_pTimeLineWidget, setVisibleRange, (r_int64)(nTotal - impl->m_nVisibleBars), (r_int64)nTotal);
                            else
                                TK_CALLFUNC(impl->m_pTimeLineWidget, setVisibleRange, (r_int64)0, (r_int64)nTotal);
                        }, Qt::QueuedConnection);
                    }
                }
            });
    }

    CKLineMainWidget::~CKLineMainWidget()
    {
        impl->m_dailyKLineConn.disconnect();
    }

    void CKLineMainWidget::setInstrument(const tks::CInstrumentDetailPtr& ptrIns)
    {
        TK_CALLFUNC(impl->m_pKLineIndexWidget, setInstrument, ptrIns);

        if (ptrIns)
        {
            const string& strMarket = ptrIns->m_stock.m_strExchangeID;
            const string& strCode   = ptrIns->m_stock.m_strInstrumentID;
            r_uint64 uKey = tkq::stockHash(strMarket, strCode);
            impl->m_uStockKey = uKey;
            impl->m_strMarket = strMarket;
            impl->m_strCode   = strCode;
            impl->m_nVisibleBars = 0;  // 切换合约时重置缩放
            // 单次调用传递全部合约信息 (市场/代码/名称/昨收价), widget 内部自行提取
            TK_CALLFUNC(impl->m_pKLineWidget, setInstrument, ptrIns);
            TK_CALLFUNC(impl->m_pTimeLineWidget, setStockKey, uKey);

            // 构造交易会话并向下传递 (隔离股票/期货/港股/期权的交易时段逻辑)
            CTradingSessionPtr ptrSession = createTradingSession(strMarket, uKey);
            TK_CALLFUNC(impl->m_pKLineWidget, setTradingSession, ptrSession);
            TK_CALLFUNC(impl->m_pTimeLineWidget, setTradingSession, ptrSession);

            // 选股后请求日线数据 + 订阅分时 (经信号 → CDataInitializer → 集中行情客户端)
            // 信号直接传 market/code, Client 层无需反查合约表
            tkd::CInstrumentCenter::instance()->subscribeTimeShare(strMarket, strCode, true);
            if (KLINE_MODE_DAILY == impl->m_nKLineMode)  // 仅日线模式下才请求日线
            {
                // 从 market 判断合约类型, 选对应的交易日
                r_int64 nMaxDate = isFutureMarket(strMarket)
                    ? tkd::CInstrumentCenter::instance()->getMaxFutureTradeDate()
                    : tkd::CInstrumentCenter::instance()->getMaxStockTradeDate();
                tkd::CInstrumentCenter::instance()->requestDailyKLine(strMarket, strCode, 0, nMaxDate);
            }
        }
    }

    void CKLineMainWidget::paintEvent(QPaintEvent* e)
    {
        Super::paintEvent(e);
    }

    void CKLineMainWidget::resizeEvent(QResizeEvent* e)
    {
        Super::resizeEvent(e);
    }

    void CKLineMainWidget::wheelEvent(QWheelEvent* e)
    {
        r_int32 nDelta = e->angleDelta().y();
        if (nDelta == 0)
        {
            Super::wheelEvent(e);
            return;
        }

        // 只在日线模式下处理缩放
        if (KLINE_MODE_TIMESHARE == impl->m_nKLineMode)
        {
            Super::wheelEvent(e);
            return;
        }

        // 获取日线数据总量 (用 count 接口避免拷贝整个 map)
        r_int32 nTotal = tkd::CInstrumentCenter::instance()->getKLineCount(impl->m_uStockKey);
        if (nTotal <= 0)
        {
            Super::wheelEvent(e);
            return;
        }

        r_int32 nCurrent = impl->m_nVisibleBars;
        if (nCurrent <= 0) nCurrent = nTotal;

        // 滚轮向上(放大): 减少可见根数; 向下(缩小): 增多可见根数
        double dFactor = (nDelta > 0) ? 0.8 : 1.25;
        r_int32 nNew = (r_int32)(nCurrent * dFactor + 0.5);  // 四舍五入, 避免小值时截断卡死
        // 保证最小步进 1 根 (nCurrent=1/2/3 时 1.25 倍截断后无变化)
        if (nNew == nCurrent)
            nNew = qBound(1, nCurrent + (nDelta > 0 ? -1 : 1), nTotal);
        nNew = qBound(1, nNew, nTotal);
        if (nNew >= nTotal) nNew = 0;

        impl->m_nVisibleBars = nNew;

        TK_CALLFUNC(impl->m_pKLineWidget, setVisibleBars, nNew);

        // 同步时间轴可见范围
        if (nNew > 0 && nNew < nTotal)
        {
            TK_CALLFUNC(impl->m_pTimeLineWidget, setVisibleRange, (r_int64)(nTotal - nNew), (r_int64)nTotal);
        }
        else
        {
            TK_CALLFUNC(impl->m_pTimeLineWidget, setVisibleRange, (r_int64)0, (r_int64)nTotal);
        }

        e->accept();
    }

    bool CKLineMainWidget::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        if (nEventID == EVT_PUSH_BUTTON_CLICKED)
        {
            // 周期按钮 ID 来自 CKLineSwitcherWidget 的 EKLineIndexID 枚举
            // ID_BTN_LINE_TIME_CHART = 1 (分时), ID_BTN_LINE_DAY = 2 (日线)
            if (nSenderID == 1)
            {
                impl->m_nKLineMode = KLINE_MODE_TIMESHARE;
                impl->m_nVisibleBars = 0;
                TK_CALLFUNC(impl->m_pKLineWidget, setKLineMode, KLINE_MODE_TIMESHARE);
                TK_CALLFUNC(impl->m_pTimeLineWidget, setKLineMode, KLINE_MODE_TIMESHARE);
                return true;
            }
            else if (nSenderID == 2)
            {
                impl->m_nKLineMode = KLINE_MODE_DAILY;
                impl->m_nVisibleBars = c_nKLineDefaultVisibleBars;
                TK_CALLFUNC(impl->m_pKLineWidget, setKLineMode, KLINE_MODE_DAILY);
                TK_CALLFUNC(impl->m_pTimeLineWidget, setKLineMode, KLINE_MODE_DAILY);
                // 同步可见根数到子控件 (价格图+量图)
                TK_CALLFUNC(impl->m_pKLineWidget, setVisibleBars, impl->m_nVisibleBars);
                // 切换到日线时请求日线数据 (如果还没加载)
                if (impl->m_uStockKey != 0)
                {
                    // 从 market 判断合约类型, 选对应的交易日
                    r_int64 nMaxDate = isFutureMarket(impl->m_strMarket)
                        ? tkd::CInstrumentCenter::instance()->getMaxFutureTradeDate()
                        : tkd::CInstrumentCenter::instance()->getMaxStockTradeDate();
                    tkd::CInstrumentCenter::instance()->requestDailyKLine(impl->m_strMarket, impl->m_strCode, 0, nMaxDate);
                    // 如果数据已加载, 立即同步时间轴范围
                    r_int32 nTotal = tkd::CInstrumentCenter::instance()->getKLineCount(impl->m_uStockKey);
                    if (nTotal > 0 && impl->m_nVisibleBars > 0 && impl->m_nVisibleBars < nTotal)
                        TK_CALLFUNC(impl->m_pTimeLineWidget, setVisibleRange, (r_int64)(nTotal - impl->m_nVisibleBars), (r_int64)nTotal);
                }
                return true;
            }
        }
        return Super::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    bool CKLineMainWidget::handleButtonClicked(r_int32 nSenderID, r_int32 uIntParam, QString qsParam, void* pParam)
    {
        return true;
    }

    void CKLineMainWidget::createUi()
    {
        tkb::CWidgetList* pMainWidgetList = new tkb::CWidgetList(Qt::Vertical, this);
        pMainWidgetList->setSpacing(0);
        pMainWidgetList->setMargin(0, 0, 0, 0);

        impl->m_pKLineIndexWidget = new CKLineSwitcherWidget(pMainWidgetList);
        pMainWidgetList->addFixedWidget(impl->m_pKLineIndexWidget, tkb::WAC_FILL);

        impl->m_pKLineWidget = new CKLineWidget(pMainWidgetList);
        pMainWidgetList->addStretchWidget(impl->m_pKLineWidget, 1, tkb::WAC_FILL);

        impl->m_pTimeLineWidget = new CTimeLineWidget(pMainWidgetList);
        impl->m_pTimeLineWidget->setFixedHeight(28);
        pMainWidgetList->addFixedWidget(impl->m_pTimeLineWidget, tkb::WAC_FILL);

        setInnerStretchWidget(pMainWidgetList);
    }
}