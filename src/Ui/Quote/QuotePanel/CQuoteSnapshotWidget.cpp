#include "CQuoteSnapshotWidget.h"
#include "CHpfStockListTable.h"
#include "CHpfStockListTableModel.h"
#include <quoter/QuoteFunc.h>
#include <QWidget/BaseWidget/CWidgetList.h>

namespace tkc
{
    /************************************************************************/
    /* class CQuoteSnapshotWidget                                           */
    /************************************************************************/
    CQuoteSnapshotWidget::CQuoteSnapshotWidget(QWidget* parent /*= nullptr*/)
        : tkb::CWidget("quote_snapshot_widget", parent)
        , m_pTable(nullptr)
    {
        createUi();
    }

    CQuoteSnapshotWidget::~CQuoteSnapshotWidget()
    {

    }

    void CQuoteSnapshotWidget::setCategoryFilter(tkq::TKSecuClass id)
    {
        if (m_pTable)
            m_pTable->setCategoryFilter(id);
    }

    void CQuoteSnapshotWidget::setWatchlistMode(bool bWatchlist)
    {
        if (m_pTable)
        {
            if (bWatchlist)
                m_pTable->loadWatchlist();
            else
                m_pTable->setCategoryFilter(tkq::TKSecuClass(0));
        }
    }

    void CQuoteSnapshotWidget::setFutureMarket(const QString& exchange, r_int32 nVarietyIndex)
    {
        if (m_pTable)
            m_pTable->loadFakeFutures(exchange, nVarietyIndex);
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
                if (m_pTable)
                {
                    CHpfStockListDataQtr qtrData = m_pTable->getDataByIndex(uIntParam);
                    if (qtrData && qtrData->m_pInstrument)
                    {
                        const r_uint64& uStockKey = tkq::stockHash(qtrData->m_pInstrument->m_stock.m_strExchangeID, qtrData->m_pInstrument->m_stock.m_strInstrumentID);
                        deliverEvent(tkb::EVT_QUOTE_SNAPSHOT_TRUN_DETAIL, -1, uStockKey);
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

        m_pTable = new CHpfStockListTable(1, pMainList);
        pMainList->setInnerStretchWidget(m_pTable);

        setInnerStretchWidget(pMainList);
    }
}
