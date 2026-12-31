#include "CQuoteSnapshotWidget.h"
#include "CHpfStockListTable.h"
#include "CHpfStockListTableModel.h"
#include "CHpfFutureListTable.h"
#include "CHpfFutureListTableModel.h"
#include <quoter/QuoteFunc.h>
#include <QWidget/BaseWidget/CWidgetList.h>
#include <QWidget/BaseWidget/CStackedWidget.h>

namespace tkc
{
    /************************************************************************/
    /* class CQuoteSnapshotWidget                                           */
    /************************************************************************/
    CQuoteSnapshotWidget::CQuoteSnapshotWidget(QWidget* parent /* = nullptr*/)
        : tkb::CWidget("quote_snapshot_widget", parent)
        , m_pStockTable(nullptr)
        , m_pFutureTable(nullptr)
        , m_pStack(nullptr)
    {
        createUi();
    }

    CQuoteSnapshotWidget::~CQuoteSnapshotWidget()
    {
    }

    void CQuoteSnapshotWidget::setCategoryFilter(tkq::TKSecuClass id)
    {
        if (m_pStack)
            m_pStack->setCurrentIndex(0);  // 切换到股票表格
        if (m_pStockTable)
            m_pStockTable->setCategoryFilter(id);
    }

    void CQuoteSnapshotWidget::setWatchlistMode(bool bWatchlist)
    {
        if (m_pStack)
            m_pStack->setCurrentIndex(0);  // 切换到股票表格
        if (m_pStockTable)
        {
            if (bWatchlist)
                m_pStockTable->loadWatchlist();
            else
                m_pStockTable->setCategoryFilter(tkq::TKSecuClass(0));
        }
    }

    void CQuoteSnapshotWidget::setFutureMarket(const QString& exchange, r_int32 nVarietyIndex,
                                               const QString& qsSpreadFilter)
    {
        // 懒加载: 首次切到期货行时才构造期货表
        if (!m_pFutureTable)
        {
            m_pFutureTable = new CHpfFutureListTable(2, m_pStack);
            m_pStack->addWidget(m_pFutureTable);   // index 1: 期货
        }
        if (m_pStack)
            m_pStack->setCurrentIndex(1);  // 切换到期货表格
        if (m_pFutureTable)
            m_pFutureTable->loadFutureInstruments(exchange, nVarietyIndex, qsSpreadFilter);
    }

    void CQuoteSnapshotWidget::paintEvent(QPaintEvent* e)
    {
        tkb::CWidget::paintEvent(e);
    }

    bool CQuoteSnapshotWidget::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        switch (nEventID)
        {
        case tkb::EVT_TABLE_ROW_DOUBLE_CLICKED:
            {
                if (m_pStack && m_pStack->currentIndex() == 1 && m_pFutureTable)
                {
                    // 期货表格双击
                    CHpfFutureListDataQtr qtrData = m_pFutureTable->getDataByIndex(uIntParam);
                    if (qtrData && qtrData->m_pInstrument)
                    {
                        const r_uint64& uKey = tkq::stockHash(qtrData->m_pInstrument->m_stock.m_strExchangeID,
                                                              qtrData->m_pInstrument->m_stock.m_strInstrumentID);
                        deliverEvent(tkb::EVT_QUOTE_SNAPSHOT_TRUN_DETAIL, -1, uKey,
                            QString::fromStdString(qtrData->m_pInstrument->m_stock.m_strExchangeID));
                    }
                }
                else if (m_pStockTable)
                {
                    // 股票表格双击
                    CHpfStockListDataQtr qtrData = m_pStockTable->getDataByIndex(uIntParam);
                    if (qtrData && qtrData->m_pInstrument)
                    {
                        const r_uint64& uKey = tkq::stockHash(qtrData->m_pInstrument->m_stock.m_strExchangeID,
                                                              qtrData->m_pInstrument->m_stock.m_strInstrumentID);
                        deliverEvent(tkb::EVT_QUOTE_SNAPSHOT_TRUN_DETAIL, -1, uKey,
                            QString::fromStdString(qtrData->m_pInstrument->m_stock.m_strExchangeID));
                    }
                }
            }
            return true;
        default:
            break;
        }
        return tkb::CWidget::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    void CQuoteSnapshotWidget::createUi()
    {
        tkb::CWidgetList* pMainList = new tkb::CWidgetList(Qt::Vertical, this);
        pMainList->setMargin(0, 0, 0, 0);

        // QStackedWidget 切换股票/期货表格
        m_pStack = new tkb::CStackedWidget(pMainList);

        m_pStockTable = new CHpfStockListTable(1, m_pStack);
        // 期货表延迟构造, 首次切到期货行时才创建
        m_pFutureTable = nullptr;

        m_pStack->addWidget(m_pStockTable);    // index 0: 股票
        m_pStack->setCurrentIndex(0);          // 默认显示股票

        pMainList->setInnerStretchWidget(m_pStack);
        setInnerStretchWidget(pMainList);
    }
}
