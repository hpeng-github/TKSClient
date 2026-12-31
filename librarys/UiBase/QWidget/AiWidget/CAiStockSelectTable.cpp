#include "CAiStockSelectTable.h"

#include <DataCenter/CQuotePriceCenter.h>
#include <DataCenter/CWatchlistManager.h>
#include <Quote/tks_QuoteStructs.h>
#include <UiResource/CThemeDef.h>
#include <UiEvent/eventDef.h>
#include <QtWidgets/qmenu.h>
#include <QtGui/qaction.h>
#include <QtGui/qevent.h>

namespace tkb
{
    /**************************************************************************/
    /* class CAiStockSelectData                                                */
    /**************************************************************************/
    CAiStockSelectData::CAiStockSelectData(const SAiStockItem& item)
        : m_qsCode(item.m_qsCode)
        , m_qsName(item.m_qsName)
        , m_qsMarket(item.m_qsMarket)
        , m_uKey(item.m_uKey)
        , m_dLastPrice(0.0)
        , m_dUpDownRate(0.0)
        , m_bInWatch(false)
    {
    }

    QString CAiStockSelectData::key()
    {
        return m_qsCode;
    }

    QString CAiStockSelectData::getDisplayQString(r_int32 nColID) const
    {
        switch (nColID)
        {
        case IDC_AI_MARKET:
            return m_qsMarket;
        case IDC_AI_CODE:
            return m_qsCode;
        case IDC_AI_NAME:
            return m_qsName;
        case IDC_AI_PRICE:
            return m_dLastPrice > 0 ? QString::number(m_dLastPrice, 'f', 2) : QStringLiteral("--");
        case IDC_AI_CHANGE:
            if (m_dUpDownRate > 0)
                return QString("+%1%").arg(m_dUpDownRate, 0, 'f', 2);
            if (m_dUpDownRate < 0)
                return QString("%1%").arg(m_dUpDownRate, 0, 'f', 2);
            return m_dLastPrice > 0 ? QStringLiteral("0.00%") : QStringLiteral("--");
        case IDC_AI_WATCH:
            return m_bInWatch ? QStringLiteral("★") : QStringLiteral("☆");
        default:
            return QString();
        }
    }

    EThemeColor CAiStockSelectData::getTextColor(r_int32 nColID) const
    {
        switch (nColID)
        {
        case IDC_AI_CODE:
            return CLR_PrimaryNormal;
        case IDC_AI_CHANGE:
            if (m_dUpDownRate > 0) return CLR_basics_Red;
            if (m_dUpDownRate < 0) return CLR_basics_Green;
            return CLR_TXT_DetailsNormal;
        case IDC_AI_WATCH:
            return m_bInWatch ? CLR_PrimaryNormal : CLR_TXT_DetailsNormal;
        default:
            return CLR_TXT_Normal;
        }
    }

    EAligns CAiStockSelectData::alignFlag(r_int32 nColID) const
    {
        return ALN_CENTER;
    }

    /**************************************************************************/
    /* class CAiStockSelectModel                                               */
    /**************************************************************************/
    r_int32 CAiStockSelectModel::columnCount() const
    {
        return IDC_AI_COL_COUNT;
    }

    QString CAiStockSelectModel::columnHeader(r_int32 nColID) const
    {
        switch (nColID)
        {
        case IDC_AI_MARKET: return QStringLiteral("市场");
        case IDC_AI_CODE:   return QStringLiteral("代码");
        case IDC_AI_NAME:   return QStringLiteral("名称");
        case IDC_AI_PRICE:  return QStringLiteral("最新价");
        case IDC_AI_CHANGE: return QStringLiteral("涨跌幅");
        case IDC_AI_WATCH:  return QStringLiteral("自选");
        default:            return QString();
        }
    }

    QVariant::Type CAiStockSelectModel::columnType(r_int32 nColID) const
    {
        return QVariant::String;
    }

    r_int32 CAiStockSelectModel::columnCompare(const IBaseTableDataQtr& left,
                                               const IBaseTableDataQtr& right) const
    {
        if (!left) return -1;
        if (!right) return 1;

        r_int32 nCol = m_nSortColumn;

        // 最新价 / 涨跌幅按数值比较
        if (nCol == IDC_AI_PRICE || nCol == IDC_AI_CHANGE)
        {
            CAiStockSelectData* pL = dynamic_cast<CAiStockSelectData*>(left.data());
            CAiStockSelectData* pR = dynamic_cast<CAiStockSelectData*>(right.data());
            double dL = pL ? (nCol == IDC_AI_PRICE ? pL->m_dLastPrice : pL->m_dUpDownRate) : 0.0;
            double dR = pR ? (nCol == IDC_AI_PRICE ? pR->m_dLastPrice : pR->m_dUpDownRate) : 0.0;
            if (dL < dR) return -1;
            if (dL > dR) return 1;
            return 0;
        }

        // 其余列按显示字符串比较
        return QString::compare(left->getDisplayQString(nCol), right->getDisplayQString(nCol));
    }

    /**************************************************************************/
    /* class CAiStockSelectTable                                               */
    /**************************************************************************/
    CAiStockSelectTable::CAiStockSelectTable(r_int32 nID, QWidget* parent)
        : CHpfTable(nID, parent, TF_HPF_COMMON)
    {
        m_pModel = QSharedPointer<CAiStockSelectModel>::create();
        setTableModel(m_pModel);

        // 表格背景 (标准主题色)
        setBackgroundColor(tkb::CLR_BasicBase);
        setPartBackgroundColor(IBaseTable::TP_HEADER, tkb::CLR_BasicHover);
        setPartBackgroundColor(IBaseTable::TP_BODY, tkb::CLR_BasicBase);
        if (m_body)
            m_body->setBackgroundColor(tkb::CLR_BasicBase);

        // 2 秒定时刷新行情价格
        setRefreshInterval(2000);

        // 右键菜单（挂在 body 上，body 才能接收行区域右键事件）
        if (m_body)
        {
            m_body->setContextMenuPolicy(Qt::CustomContextMenu);
            connect(m_body, &QWidget::customContextMenuRequested,
                    this, &CAiStockSelectTable::onContextMenu);
        }
    }

    void CAiStockSelectTable::loadStocks(const QList<SAiStockItem>& vStocks)
    {
        QList<IBaseTableDataQtr> dataList;
        dataList.reserve(vStocks.size());

        for (r_int32 i = 0; i < vStocks.size(); ++i)
        {
            const SAiStockItem& item = vStocks[i];
            dataList.append(QSharedPointer<CAiStockSelectData>::create(item));
        }

        if (m_pModel)
            m_pModel->reloadData(dataList);

        // 重建 uKey → 行号 索引（reloadData 后可能已排序）
        m_rowIndexByKey.clear();
        if (m_pModel)
        {
            for (r_int32 i = 0; i < m_pModel->rowCount(); ++i)
            {
                IBaseTableDataQtr qData = m_pModel->getDataByIndex(i);
                CAiStockSelectData* pData = dynamic_cast<CAiStockSelectData*>(qData.data());
                if (pData && pData->m_uKey != 0)
                    m_rowIndexByKey[pData->m_uKey] = i;
            }
        }

        adjustColumnWidth();
        recalcAndUpdate(size());

        refreshPrices();
        refreshWatchlist();
    }

    void CAiStockSelectTable::refreshPrices()
    {
        if (!m_pModel) return;

        tkd::CQuotePriceCenter* pPriceCenter = tkd::CQuotePriceCenter::instance();
        if (!pPriceCenter) return;

        r_int32 nRowCount = m_pModel->rowCount();
        for (r_int32 i = 0; i < nRowCount; ++i)
        {
            IBaseTableDataQtr qData = m_pModel->getDataByIndex(i);
            CAiStockSelectData* pData = dynamic_cast<CAiStockSelectData*>(qData.data());
            if (!pData || pData->m_uKey == 0) continue;

            tks::CStockInstrumentPricePtr pPrice = pPriceCenter->getPrice(pData->m_uKey);
            if (pPrice)
            {
                pData->m_dLastPrice  = pPrice->m_dLastPrice;
                pData->m_dUpDownRate = pPrice->m_dUpDownRate;
            }
        }
        markDataDirty();
    }

    void CAiStockSelectTable::refreshWatchlist()
    {
        if (!m_pModel) return;

        tkd::CWatchlistManager* pWl = tkd::CWatchlistManager::instance();
        if (!pWl) return;

        r_int32 nRowCount = m_pModel->rowCount();
        for (r_int32 i = 0; i < nRowCount; ++i)
        {
            IBaseTableDataQtr qData = m_pModel->getDataByIndex(i);
            CAiStockSelectData* pData = dynamic_cast<CAiStockSelectData*>(qData.data());
            if (!pData || pData->m_uKey == 0) continue;

            pData->m_bInWatch = pWl->contains(pData->m_uKey);
        }
        markDataDirty();
    }

    void CAiStockSelectTable::adjustColumnWidth()
    {
        // 不调基类 adjustColumnWidth — 否则 m_bColumnWidthInited 被置 true,
        // 后续 resize 时 recalcAndUpdate 只调 moveColumns 不重新计算列宽.
        // 不调基类则 m_bColumnWidthInited 保持 false, 框架每次 resize 自动调本函数.
        // (与合约列表 CHpfCompactTable::adjustColumnWidth 做法一致)

        // 固定列宽: 市场=70, 代码=100, 最新价=100, 涨跌幅=100, 自选=60
        // 名称列动态计算填满剩余空间
        updateColumnWidth(IDC_AI_MARKET, 70);
        updateColumnWidth(IDC_AI_CODE, 100);
        updateColumnWidth(IDC_AI_PRICE, 100);
        updateColumnWidth(IDC_AI_CHANGE, 100);
        updateColumnWidth(IDC_AI_WATCH, 60);
        r_int32 nNameW = width() - 70 - 100 - 100 - 100 - 60 - 20;  // 留 20px 给滚动条
        if (nNameW < 80) nNameW = 80;
        updateColumnWidth(IDC_AI_NAME, nNameW);
        applyColumnLayout();
    }

    void CAiStockSelectTable::onRefreshTick()
    {
        // 基类：snapshotDisplay + 重绘
        CHpfTable::onRefreshTick();
        // 定时刷新行情价格
        refreshPrices();
    }

    bool CAiStockSelectTable::handleEvent(r_int32 nEventID, r_int32 nSenderID,
                                          r_uint64 uIntParam, QString qsParam,
                                          void* pParam)
    {
        if (nEventID == EVT_TABLE_ROW_DOUBLE_CLICKED)
        {
            r_int32 nRow = static_cast<r_int32>(uIntParam);
            if (m_pModel && nRow >= 0 && nRow < m_pModel->rowCount())
            {
                IBaseTableDataQtr qData = m_pModel->getDataByIndex(nRow);
                CAiStockSelectData* pData = dynamic_cast<CAiStockSelectData*>(qData.data());
                if (pData)
                    emit stockDoubleClicked(pData->m_qsCode);
            }
            return true;  // 拦截，停止向上传递
        }
        return CHpfTable::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    void CAiStockSelectTable::onContextMenu(const QPoint& pos)
    {
        if (!m_pModel || !m_body) return;

        r_int32 nRow = m_body->yToRowIndex(static_cast<r_int32>(pos.y()));
        if (nRow < 0 || nRow >= m_pModel->rowCount()) return;

        m_body->setSelectedRow(nRow);
        m_body->updateColumns();

        IBaseTableDataQtr qData = m_pModel->getDataByIndex(nRow);
        CAiStockSelectData* pData = dynamic_cast<CAiStockSelectData*>(qData.data());
        if (!pData) return;

        QMenu menu(this);
        QAction* pActWatch = menu.addAction(pData->m_bInWatch
            ? QStringLiteral("移除自选") : QStringLiteral("加入自选"));
        menu.addSeparator();
        QAction* pActDetail = menu.addAction(QStringLiteral("查看详情"));

        QAction* pSelected = menu.exec(m_body->mapToGlobal(pos));
        if (pSelected == pActWatch)
        {
            emit watchlistToggleRequested(pData->m_uKey, !pData->m_bInWatch);
            // 同步刷新自选状态（信号槽为直连，管理器已更新）
            refreshWatchlist();
            if (m_body) m_body->updateColumns();
        }
        else if (pSelected == pActDetail)
        {
            emit stockDoubleClicked(pData->m_qsCode);
        }
    }

} // namespace tkb
