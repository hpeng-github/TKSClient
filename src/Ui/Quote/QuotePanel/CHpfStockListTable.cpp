#include "CHpfStockListTable.h"
#include "CHpfStockListTableModel.h"

#include <algorithm>
#include <functional>
#include <thread>

#include <QFontMetrics>
#include <QPointer>
#include <QtWidgets/QMenu>

#include <QtAwesome/QtAwesome.h>

#include <utils/Log/CLogCenter.h>
#include <QDebug>
#include <DataCenter/CInstrumentCenter.h>
#include <DataCenter/CQuotePriceCenter.h>
#include <DataCenter/CWatchlistManager.h>
#include <Env/CUserSettings.h>
#include <Quote/tks_QuoteStructs.h>
#include <quoter/QuoteFunc.h>
#include <UiResource/CQtAwesomeHelper.h>
#include <UiResource/CThemeManager.h>
#include <QWidget/BaseTable/Delegate/CFlashDelegate.h>
#include <QWidget/BaseTable/CHpfTableBody.h>
#include <QWidget/BaseTable/CTableDef.h>
#include <utils/Func/CMathex.h>
#include <utils/Func/strings.h>
#include <quoter/SecurityCategory.h>

namespace tkc
{
    static const QString kSecQuote      = "quote";
    static const QString kKeyRefreshMs  = "refreshIntervalMs";

    /************************************************************************/
    /* class CHpfStockListTable                                             */
    /************************************************************************/
    CHpfStockListTable::CHpfStockListTable(r_int32 nID, QWidget* parent/* = nullptr*/, tkb::ETableFlags flags/* = tkb::TF_HPF_COMMON | tkb::TF_SHOW_HEADER_SEPARATOR*/)
        : tkb::CHpfTable(nID, parent, flags)
        , m_filterCategory(0)
        , m_bWatchlistMode(false)
        , m_pFlashTimer(nullptr)
    {
        setBackgroundColor(tkb::CLR_WIDGET_Quote);
        setPartBackgroundColor(TP_COUNT, tkb::CLR_WIDGET_Quote);

        setTableModel(QSharedPointer<CHpfStockListTableModel>::create());

        // ── 最新价闪烁 (仅挂在最新价列) ──
        if (m_body)
        {
            m_pFlashDelegate = QSharedPointer<tkb::CFlashDelegate>::create(IDC_LastPrice, m_body);
            tkb::CHpfTableBodyColumn* pCol = m_body->getColumnByIndex(IDC_LastPrice);
            if (pCol)
                pCol->setDelegate(m_pFlashDelegate);
        }

        // ── 3s 统一刷新定时器 (基类管理, 屏蔽外部重绘) ──
        r_int32 nInterval = loadRefreshInterval();
        setRefreshInterval(nInterval);

        // ── 监听设置变更, 实时更新刷新间隔 ──
        m_settingsConn = tksc::CUserSettings::instance()->settingChanged.connect(
            [this](const QString& section, const QString& key) {
                if (section != kSecQuote || key != kKeyRefreshMs)
                    return;
                QPointer<CHpfStockListTable> pThis(this);
                if (!pThis)
                    return;
                QMetaObject::invokeMethod(pThis, [pThis]() {
                    if (pThis)
                        pThis->setRefreshInterval(pThis->loadRefreshInterval());
                }, Qt::QueuedConnection);
            });
    }

    CHpfStockListTable::~CHpfStockListTable()
    {
        if (m_pFlashTimer)
        {
            m_pFlashTimer->stop();
            delete m_pFlashTimer;
        }
    }

    r_int32 CHpfStockListTable::loadRefreshInterval() const
    {
        r_int32 nMs = tksc::CUserSettings::instance()->getInt(kSecQuote, kKeyRefreshMs, 3000);
        return qMax(1000, nMs);  // 最小 1 秒
    }

    CHpfStockListDataQtr CHpfStockListTable::getDataByKey(const QString& qsKey) const
    {
        QSharedPointer<CHpfStockListTableModel> pModel = model();
        TK_NULL(pModel, CHpfStockListDataQtr());
        return qSharedPointerCast<CHpfStockListData>(pModel->getDataByKey(qsKey));
    }

    CHpfStockListDataQtr CHpfStockListTable::getDataByIndex(r_int32 nRowIndex) const
    {
        QSharedPointer<CHpfStockListTableModel> pModel = model();
        TK_NULL(pModel, CHpfStockListDataQtr());
        return qSharedPointerCast<CHpfStockListData>(pModel->getDataByIndex(nRowIndex));
    }

    void CHpfStockListTable::setTableModel(QSharedPointer<CHpfStockListTableModel> pModel)
    {
        tkb::CHpfTable::setTableModel(pModel);

        if (m_body)
        {
            m_body->setContextMenuPolicy(Qt::CustomContextMenu);
            QObject::connect(m_body, &QWidget::customContextMenuRequested,
                             this, &CHpfStockListTable::onContextMenu);
        }

        std::function<void()> fnLoad = [this]() {
            QPointer<CHpfStockListTable> pThis(this);
            if (!pThis) return;
            QMetaObject::invokeMethod(pThis, [pThis]() {
                if (pThis && !pThis->m_bWatchlistMode)
                    pThis->loadInstruments();
            }, Qt::QueuedConnection);
        };
        m_instrumentsConn = tkd::CInstrumentCenter::instance()->connectInstrumentsChanged(fnLoad);
        // 不在这里调 fnLoad()，由 CQuoteStockListPanel::createUi() 的 QTimer::singleShot(0) 统一触发

        m_watchlistConn = tkd::CWatchlistManager::instance()->connectChanged([this]() {
            QPointer<CHpfStockListTable> pThis(this);
            if (!pThis) return;
            QMetaObject::invokeMethod(pThis, [pThis]() {
                if (pThis && pThis->m_bWatchlistMode)
                    pThis->loadWatchlist();
            }, Qt::QueuedConnection);
        });

        // 订阅价格变更: 更新数据 + 标记闪烁 (不触发重绘, 由3s定时器统一刷新)
        m_priceConn = tkd::CQuotePriceCenter::instance()->connectPriceChanged(
            [this](const std::vector<tks::CStockInstrumentPricePtr>& prices) {
                QPointer<CHpfStockListTable> pThis(this);
                if (!pThis) return;
                std::vector<tks::CStockInstrumentPricePtr> pricesCopy = prices;
                QMetaObject::invokeMethod(pThis, [pThis, pricesCopy]() {
                    if (pThis && pThis->isVisible())
                        pThis->onPriceChanged(pricesCopy);
                }, Qt::QueuedConnection);
            });
    }

    void CHpfStockListTable::loadInstruments()
    {
        m_bWatchlistMode = false;

        // 捕获过滤条件, 数据准备放到后台线程
        auto filterCategory = m_filterCategory;
        QPointer<CHpfStockListTable> pGuard(this);

        std::thread([pGuard, filterCategory]() {
            // === 后台线程: 获取合约 + 创建数据 + 缓存价格 ===

            boost::shared_ptr<const std::vector<tks::CStockInstrumentDetailPtr> > instruments =
                tkd::CInstrumentCenter::instance()->getInstrumentsByCategory(filterCategory);
            if (!instruments || instruments->empty())
            {
                QList<tkb::IBaseTableDataQtr> emptyList;
                QMetaObject::invokeMethod(pGuard.data(), [pGuard, emptyList]() mutable {
                    if (!pGuard) return;
                    QSharedPointer<CHpfStockListTableModel> pModel = pGuard->model();
                    if (pModel) pModel->reloadData(emptyList);
                    pGuard->adjustColumnWidth();
                    pGuard->recalcAndUpdate(pGuard->size());
                    pGuard->update();
                }, Qt::QueuedConnection);
                return;
            }

            tkq::SecurityType stFilter(filterCategory);
            bool bConvBondOnly = (stFilter.majorKind() == tkq::SecurityType::MAJOR_KIND_BOND &&
                                  stFilter.market() == 0 && stFilter.minorKind() == 0);

            tkd::CQuotePriceCenter* pPriceCenter = tkd::CQuotePriceCenter::instance();

            QList<tkb::IBaseTableDataQtr> dataList;
            dataList.reserve(static_cast<r_int32>(instruments->size()));

            QHash<r_uint64, r_int32> rowIndex;

            for (size_t i = 0; i < instruments->size(); ++i)
            {
                const tks::CStockInstrumentDetailPtr& ptrIns = (*instruments)[i];
                if (!ptrIns) continue;

                if (bConvBondOnly && !tkq::isConvBond(ptrIns->m_stock.m_uSecurityID))
                    continue;

                CHpfStockListDataQtr qData = QSharedPointer<CHpfStockListData>::create();
                qData->m_qsCode = tkb::sToTr(ptrIns->m_stock.m_strInstrumentID);
                qData->m_qsName = tkb::sToTr(ptrIns->m_stock.m_strInstrumentName);
                qData->m_pInstrument = ptrIns;

                // 缓存价格 (后台线程读取 CQuotePriceCenter)
                r_uint64 uKey = tkq::stockHash(ptrIns->m_stock.m_strExchangeID,
                                               ptrIns->m_stock.m_strInstrumentID);
                if (pPriceCenter)
                {
                    tks::CStockInstrumentPricePtr ptrPrice = pPriceCenter->getPrice(uKey);
                    if (ptrPrice)
                    {
                        qData->m_dLastPrice   = ptrPrice->m_dLastPrice;
                        qData->m_dUpDownRate  = ptrPrice->m_dUpDownRate;
                        qData->m_dUpDown      = ptrPrice->m_dUpDown;
                        qData->m_dOpen        = ptrPrice->m_dOpenPrice;
                        qData->m_dHighest     = ptrPrice->m_dHighestPrice;
                        qData->m_dLowest      = ptrPrice->m_dLowestPrice;
                        qData->m_dAvgPrice    = (ptrPrice->m_dVolume > 0.0)
                                              ? ptrPrice->m_dAmount / (ptrPrice->m_dVolume * tkq::lotMultiplier(ptrIns->m_stock.m_uSecurityID)) : 0.0;
                        qData->m_dVolume      = ptrPrice->m_dVolume;
                        qData->m_dAmount      = ptrPrice->m_dAmount;
                    }
                }

                // 同步 display 字段 (纯数据操作, 线程安全)
                qData->snapshotDisplay();

                rowIndex[uKey] = dataList.size();
                dataList.append(qData);
            }

            // === 主线程: 应用到 UI ===
            QMetaObject::invokeMethod(pGuard.data(), [pGuard, dataList, rowIndex]() mutable {
                if (!pGuard) return;

                QSharedPointer<CHpfStockListTableModel> pModel = pGuard->model();
                if (!pModel) return;

                pGuard->setUpdatesEnabled(false);
                pModel->reloadData(dataList);
                pModel->enableAllDualDisplay(true);
                if (pGuard->m_pFlashDelegate) pGuard->m_pFlashDelegate->clear();

                pGuard->m_rowIndexByStockHash = rowIndex;
                pGuard->adjustColumnWidth();
                pGuard->setUpdatesEnabled(true);
                pGuard->recalcAndUpdate(pGuard->size());
                pGuard->update();
            }, Qt::QueuedConnection);
        }).detach();
    }

    void CHpfStockListTable::setCategoryFilter(tkq::TKSecuClass id)
    {
        m_bWatchlistMode = false;
        m_filterCategory = id;
        loadInstruments();
    }

    void CHpfStockListTable::loadWatchlist()
    {
        m_bWatchlistMode = true;
        QSharedPointer<CHpfStockListTableModel> pModel = model();
        if (!pModel) return;

        std::vector<r_uint64> watchKeys = tkd::CWatchlistManager::instance()->getWatchlist();
        QList<tkb::IBaseTableDataQtr> dataList;
        dataList.reserve(static_cast<r_int32>(watchKeys.size()));

        for (size_t i = 0; i < watchKeys.size(); ++i)
        {
            tks::CStockInstrumentDetailPtr ptrIns = tkd::CInstrumentCenter::instance()->getInstrument(watchKeys[i]);
            if (!ptrIns) continue;
            CHpfStockListDataQtr qData = QSharedPointer<CHpfStockListData>::create();
            qData->m_qsCode = tkb::sToTr(ptrIns->m_stock.m_strInstrumentID);
            qData->m_qsName = tkb::sToTr(ptrIns->m_stock.m_strInstrumentName);
            qData->m_pInstrument = ptrIns;
            dataList.append(qData);
        }

        setUpdatesEnabled(false);
        pModel->reloadData(dataList);
        pModel->enableAllDualDisplay(true);  // 开启双缓冲
        if (m_pFlashDelegate) m_pFlashDelegate->clear();

        // 构建 stockHash → 行号 索引
        m_rowIndexByStockHash.clear();
        for (r_int32 i = 0; i < pModel->rowCount(); ++i)
        {
            tkb::IBaseTableDataQtr qData = pModel->getDataByIndex(i);
            CHpfStockListData* pData = dynamic_cast<CHpfStockListData*>(qData.data());
            if (!pData || !pData->m_pInstrument) continue;
            r_uint64 uKey = tkq::stockHash(pData->m_pInstrument->m_stock.m_strExchangeID,
                                           pData->m_pInstrument->m_stock.m_strInstrumentID);
            m_rowIndexByStockHash[uKey] = i;
        }
        applyCachedPrices();  // 从 CQuotePriceCenter 缓存补回已有价格
        // 同步 display 字段 (applyCachedPrices 只写 live)
        for (r_int32 i = 0; i < pModel->rowCount(); ++i)
        {
            tkb::IBaseTableDataQtr q = pModel->getDataByIndex(i);
            if (q) q->snapshotDisplay();
        }
        adjustColumnWidth();
        setUpdatesEnabled(true);
        recalcAndUpdate(size());
        update();
    }

    /************************************************************************/
    /* 从 CQuotePriceCenter 缓存补回价格 (reloadData 后调用, 避免丢失全推快照) */
    /************************************************************************/
    void CHpfStockListTable::applyCachedPrices()
    {
        QSharedPointer<CHpfStockListTableModel> pModel = model();
        if (!pModel) return;

        tkd::CQuotePriceCenter* pPriceCenter = tkd::CQuotePriceCenter::instance();
        if (!pPriceCenter) return;

        r_int32 nRowCount = pModel->rowCount();
        for (r_int32 i = 0; i < nRowCount; ++i)
        {
            tkb::IBaseTableDataQtr qData = pModel->getDataByIndex(i);
            CHpfStockListData* pData = dynamic_cast<CHpfStockListData*>(qData.data());
            if (!pData || !pData->m_pInstrument) continue;

            r_uint64 uKey = tkq::stockHash(pData->m_pInstrument->m_stock.m_strExchangeID,
                                           pData->m_pInstrument->m_stock.m_strInstrumentID);
            tks::CStockInstrumentPricePtr ptrPrice = pPriceCenter->getPrice(uKey);
            if (!ptrPrice) continue;

            pData->m_dLastPrice   = ptrPrice->m_dLastPrice;
            pData->m_dUpDownRate  = ptrPrice->m_dUpDownRate;
            pData->m_dUpDown      = ptrPrice->m_dUpDown;
            pData->m_dOpen        = ptrPrice->m_dOpenPrice;
            pData->m_dHighest     = ptrPrice->m_dHighestPrice;
            pData->m_dLowest      = ptrPrice->m_dLowestPrice;
            pData->m_dAvgPrice    = (ptrPrice->m_dVolume > 0.0)
                                  ? ptrPrice->m_dAmount / (ptrPrice->m_dVolume * tkq::lotMultiplier(pData->m_pInstrument->m_stock.m_uSecurityID)) : 0.0;
            pData->m_dVolume      = ptrPrice->m_dVolume;
            pData->m_dAmount      = ptrPrice->m_dAmount;
        }
    }

    void CHpfStockListTable::onContextMenu(const QPoint& pos)
    {
        QSharedPointer<CHpfStockListTableModel> pModel = model();
        if (!pModel || !m_body) return;

        r_int32 nRow = m_body->yToRowIndex(static_cast<r_int32>(pos.y()));
        if (nRow < 0 || nRow >= pModel->rowCount()) return;

        m_body->setSelectedRow(nRow);
        m_body->updateColumns();

        CHpfStockListDataQtr pData = getDataByIndex(nRow);
        if (!pData || !pData->m_pInstrument) return;

        r_uint64 uKey = tkq::stockHash(pData->m_pInstrument->m_stock.m_strExchangeID,
                                       pData->m_pInstrument->m_stock.m_strInstrumentID);
        bool bInWatchlist = tkd::CWatchlistManager::instance()->contains(uKey);

        QMenu menu(this);
        menu.setStyleSheet(
            "QMenu { background: #1E2438; border: 1px solid #2D3654; border-radius: 6px; padding: 4px; }"
            "QMenu::item { padding: 6px 24px 6px 8px; border-radius: 4px; color: #C8D0E0; }"
            "QMenu::item:selected { background: #2D3654; color: #FFFFFF; }"
            "QMenu::icon { padding-left: 8px; }"
            "QMenu::separator { height: 1px; background: #2D3654; margin: 4px 8px; }");

        tkb::CQtAwesomeHelper::instance()->init();
        QVariantMap iconOpts{
            {"color", QVariant::fromValue(QColor("#C8D0E0"))},
            {"color-selected", QVariant::fromValue(QColor("#FFFFFF"))},
            {"size", 16}};

        QAction* pActFav = menu.addAction(bInWatchlist ? QStringLiteral("移出自选") : QStringLiteral("加入自选"));
        pActFav->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid,
            bInWatchlist ? fa::fa_xmark : fa::fa_star, iconOpts));

        // 交易规则信息项 (T+0/T+1), 仅展示不可点击
        tkq::SecurityType secType(pData->m_pInstrument->m_stock.m_uSecurityID);
        bool bT0 = secType.isT0();
        QAction* pActTradeRule = menu.addAction(bT0 ? QStringLiteral("T+0 交易") : QStringLiteral("T+1 交易"));
        pActTradeRule->setEnabled(false);  // 仅展示, 不可点击
        pActTradeRule->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid,
            bT0 ? fa::fa_bolt : fa::fa_clock, iconOpts));

        menu.addSeparator();
        QAction* pActDetail = menu.addAction(QStringLiteral("查看详情"));
        pActDetail->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_chart_line, iconOpts));

        QAction* pSelected = menu.exec(m_body->mapToGlobal(pos));
        if (pSelected == pActFav)
        {
            if (bInWatchlist) tkd::CWatchlistManager::instance()->removeStock(uKey);
            else tkd::CWatchlistManager::instance()->addStock(uKey);
        }
        else if (pSelected == pActDetail)
        {
            deliverEvent(tkb::EVT_QUOTE_SNAPSHOT_TRUN_DETAIL, -1, uKey,
                QString::fromStdString(pData->m_pInstrument->m_stock.m_strExchangeID));
        }
    }

    void CHpfStockListTable::adjustColumnWidth()
    {
        tkb::CHpfTable::adjustColumnWidth();

        QSharedPointer<CHpfStockListTableModel> pModel = model();
        if (!pModel) return;

        QFontMetrics fm(TK_FNT(pModel->columnFont(IDC_LastPrice)));
        r_int32 nMinPriceWidth = fm.horizontalAdvance(QStringLiteral("1234.22"))
            + tkb::TABLE_COL_MINIMUM_MARGIN * 2 + pModel->borderWidth() * 2;

        for (r_int32 idx = IDC_LastPrice; idx <= IDC_LimitUp; ++idx)
        {
            if (columnWidth(idx) < nMinPriceWidth)
                updateColumnWidth(idx, nMinPriceWidth);
        }
        applyColumnLayout();
    }

    /************************************************************************/
    /* 价格回调: 存入待刷新缓冲 (不写数据对象, 不触发重绘)                   */
    /************************************************************************/
    void CHpfStockListTable::onPriceChanged(const std::vector<tks::CStockInstrumentPricePtr>& prices)
    {
        QSharedPointer<CHpfStockListTableModel> pModel = model();
        if (!pModel) return;

        // 直接写 live 字段, 不触发重绘
        // display 字段由基类 onRefreshTick → snapshotDisplay 同步
        for (size_t i = 0; i < prices.size(); ++i)
        {
            const tks::CStockInstrumentPricePtr& ptrPrice = prices[i];
            if (!ptrPrice) continue;

            r_uint64 uKey = tkq::stockHash(ptrPrice->m_stock.m_strExchangeID,
                                           ptrPrice->m_stock.m_strInstrumentID);
            QHash<r_uint64, r_int32>::iterator it = m_rowIndexByStockHash.find(uKey);
            if (it == m_rowIndexByStockHash.end())
                continue;

            r_int32 nRow = it.value();
            tkb::IBaseTableDataQtr qData = pModel->getDataByIndex(nRow);
            CHpfStockListData* pData = dynamic_cast<CHpfStockListData*>(qData.data());
            if (!pData) continue;

            pData->m_dLastPrice   = ptrPrice->m_dLastPrice;
            pData->m_dUpDownRate  = ptrPrice->m_dUpDownRate;
            pData->m_dUpDown      = ptrPrice->m_dUpDown;
            pData->m_dOpen        = ptrPrice->m_dOpenPrice;
            pData->m_dHighest     = ptrPrice->m_dHighestPrice;
            pData->m_dLowest      = ptrPrice->m_dLowestPrice;
            pData->m_dAvgPrice    = (ptrPrice->m_dVolume > 0.0)
                                  ? ptrPrice->m_dAmount / (ptrPrice->m_dVolume * tkq::lotMultiplier(pData->m_pInstrument->m_stock.m_uSecurityID)) : 0.0;
            pData->m_dVolume      = ptrPrice->m_dVolume;
            pData->m_dAmount      = ptrPrice->m_dAmount;
        }
        markDataDirty();
    }

    /************************************************************************/
    /* 3s 定时器统一刷新: 写入待刷新数据 → 标记闪烁 → 重绘                   */
    /************************************************************************/
    void CHpfStockListTable::onRefreshTick()
    {
        // 无新价格时跳过 (避免每3s遍历全部行做flash检测)
        if (!isDataDirty())
            return;
        QSharedPointer<CHpfStockListTableModel> pModel = model();
        if (!pModel || !m_pFlashDelegate || !m_body)
        {
            tkb::CHpfTable::onRefreshTick();  // 基类: snapshot + updateColumns
            return;
        }

        r_int32 nRowCount = pModel->rowCount();
        bool bAnyFlash = false;

        // 只遍历可见行 (viewport 内), 不可见行的闪烁用户看不到
        r_int32 nRowStart = m_body->rowStartIndex();
        r_int32 nRowEnd = m_body->rowEndIndex(false);
        if (nRowStart < 0) nRowStart = 0;
        if (nRowEnd < 0 || nRowEnd > nRowCount) nRowEnd = nRowCount;

        for (r_int32 nRow = nRowStart; nRow < nRowEnd; ++nRow)
        {
            tkb::IBaseTableDataQtr qData = pModel->getDataByIndex(nRow);
            CHpfStockListData* pData = dynamic_cast<CHpfStockListData*>(qData.data());
            if (!pData) continue;

            double dLive = pData->m_dLastPrice.live();
            double dDisp = pData->m_dLastPrice.display();

            if (!tku::isZero(dDisp))
            {
                if (tku::isGreater(dLive, dDisp))
                {
                    m_pFlashDelegate->flashRow(nRow, tkb::FD_Up);
                    bAnyFlash = true;
                }
                else if (tku::isLess(dLive, dDisp))
                {
                    m_pFlashDelegate->flashRow(nRow, tkb::FD_Down);
                    bAnyFlash = true;
                }
            }
        }

        // 基类: snapshotDisplay (live→display) + updateColumns (重绘)
        tkb::CHpfTable::onRefreshTick();

        // 清理过期闪烁
        m_pFlashDelegate->tick();

        // 启动闪烁动画定时器 (仅在有活跃闪烁时)
        if (bAnyFlash && !m_pFlashTimer)
        {
            m_pFlashTimer = new QTimer(this);
            m_pFlashTimer->setInterval(350); // ~3fps: 降低渐变刷新频率, 平衡视觉效果与 CPU 开销
            connect(m_pFlashTimer, &QTimer::timeout, this, &CHpfStockListTable::onFlashTick);
        }
        if (bAnyFlash && m_pFlashTimer && !m_pFlashTimer->isActive())
            m_pFlashTimer->start();
    }

    /************************************************************************/
    /* 闪烁动画回调: 清理过期闪烁 + 重绘 (不更新数据, 仅动画衰变)           */
    /************************************************************************/
    void CHpfStockListTable::onFlashTick()
    {
        if (!m_pFlashDelegate)
            return;

        m_pFlashDelegate->tick();

        if (m_body)
            m_body->updateColumns();

        // 无活跃闪烁时停止定时器
        if (!m_pFlashDelegate->hasActiveFlash())
        {
            if (m_pFlashTimer)
                m_pFlashTimer->stop();
        }
    }

}
