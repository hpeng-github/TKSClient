#include "CHpfStockListTable.h"
#include "CHpfStockListTableModel.h"

#include <algorithm>
#include <functional>

#include <QFontMetrics>
#include <QPointer>
#include <QTime>
#include <QRandomGenerator>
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
#include <QWidget/BaseTable/CFlashDelegate.h>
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
    CHpfStockListTable::CHpfStockListTable(r_int32 nID, QWidget* parent/* = nullptr*/, tkb::ETableFlags flags/* = tkb::TF_TOP_ROW_COMPLETE | tkb::TF_SHOW_PLACEHOLDER | tkb::TF_SHOW_HEADER_SEPARATOR*/)
        : tkb::CHpfTable(nID, parent, flags)
        , m_filterCategory(0)
        , m_bWatchlistMode(false)
        , m_pFlashTimer(nullptr)
        , m_bFakeFutureMode(false)
        , m_pFakeTimer(nullptr)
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
        if (m_pFakeTimer)
        {
            m_pFakeTimer->stop();
            delete m_pFakeTimer;
        }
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
                if (pThis) pThis->loadInstruments();
            }, Qt::QueuedConnection);
        };
        m_instrumentsConn = tkd::CInstrumentCenter::instance()->connectInstrumentsChanged(fnLoad);
        fnLoad();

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
        if (m_pFakeTimer) m_pFakeTimer->stop();
        m_bFakeFutureMode = false;

        QSharedPointer<CHpfStockListTableModel> pModel = model();
        if (!pModel) return;

        boost::shared_ptr<const std::vector<tks::CStockInstrumentDetailPtr> > instruments =
            tkd::CInstrumentCenter::instance()->getInstrumentsByCategory(m_filterCategory);
        if (!instruments || instruments->empty())
            return;

        QList<tkb::IBaseTableDataQtr> dataList;
        dataList.reserve(static_cast<r_int32>(instruments->size()));

        for (size_t i = 0; i < instruments->size(); ++i)
        {
            const tks::CStockInstrumentDetailPtr& ptrIns = (*instruments)[i];
            if (!ptrIns) continue;

            // 可转债标签: 债券大类中仅显示可转债
            tkq::SecurityType stFilter(m_filterCategory);
            if (stFilter.majorKind() == tkq::SecurityType::MAJOR_KIND_BOND &&
                stFilter.market() == 0 && stFilter.board() == 0)
            {
                if (!tkq::isConvBond(ptrIns->m_stock.m_uSecurityID))
                    continue;
            }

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

        // 构建 stockHash → 行号 索引 (onPriceChanged 直接定位 pData)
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

        applyCachedPrices();  // 从 CQuotePriceCenter 缓存补回已有价格 (避免 reloadData 丢失)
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

    void CHpfStockListTable::setCategoryFilter(tkq::TKSecuClass id)
    {
        m_bFakeFutureMode = false;
        m_bWatchlistMode = false;
        m_filterCategory = id;
        loadInstruments();
    }

    void CHpfStockListTable::loadWatchlist()
    {
        m_bFakeFutureMode = false;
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
        adjustColumnWidth();
        setUpdatesEnabled(true);
        recalcAndUpdate(size());
        update();
    }

    /************************************************************************/
    /* 假期货数据 — 按交易所生成合约列表 + 定时刷新假价格                    */
    /************************************************************************/
    struct FakeVariety
    {
        const char* code;
        const char* name;
        double basePrice;
    };

    // 各交易所品种定义
    static const FakeVariety s_cffexVar[] = {
        {"IF", "沪深300"}, {"IH", "上证50"}, {"IC", "中证500"}, {"IM", "中证1000"},
        {"T",  "十年国债"}, {"TF", "五年国债"}, {"TS", "二年国债"},
    };
    static const FakeVariety s_shfeVar[] = {
        {"CU", "铜"}, {"AL", "铝"}, {"ZN", "锌"}, {"PB", "铅"}, {"NI", "镍"}, {"SN", "锡"},
        {"AU", "黄金"}, {"AG", "白银"}, {"RB", "螺纹钢"}, {"HC", "热轧卷板"},
        {"SS", "不锈钢"}, {"FU", "燃料油"}, {"BU", "沥青"}, {"RU", "橡胶"}, {"SP", "纸浆"},
    };
    static const FakeVariety s_dceVar[] = {
        {"A",  "豆一"}, {"M",  "豆粕"}, {"Y",  "豆油"}, {"P",  "棕榈油"},
        {"C",  "玉米"}, {"CS", "玉米淀粉"}, {"JD", "鸡蛋"},
        {"L",  "塑料"}, {"V",  "PVC"}, {"PP", "聚丙烯"},
        {"J",  "焦炭"}, {"JM", "焦煤"}, {"I",  "铁矿石"},
        {"EG", "乙二醇"}, {"EB", "苯乙烯"}, {"PG", "液化气"},
    };
    static const FakeVariety s_czceVar[] = {
        {"SR", "白糖"}, {"CF", "棉花"}, {"TA", "PTA"}, {"MA", "甲醇"},
        {"OI", "菜油"}, {"RM", "菜粕"}, {"SF", "硅铁"}, {"SM", "锰硅"},
        {"FG", "玻璃"}, {"AP", "苹果"}, {"CJ", "红枣"}, {"UR", "尿素"},
        {"SA", "纯碱"}, {"PF", "短纤"}, {"SH", "烧碱"},
    };
    static const FakeVariety s_ineVar[] = {
        {"SC", "原油"}, {"LU", "低硫燃油"}, {"BC", "国际铜"}, {"NR", "20号胶"}, {"EU", "欧线集运"},
    };
    static const FakeVariety s_gfexVar[] = {
        {"SI", "工业硅"}, {"LC", "碳酸锂"},
    };

    struct FakeVarSet { const FakeVariety* items; r_int32 count; const char* exchange; r_uint64 market; };
    static const FakeVarSet s_fakeVarSets[] = {
        { s_cffexVar, (r_int32)(sizeof(s_cffexVar)/sizeof(s_cffexVar[0])),    "IF",  tkq::SecurityType::MARKET_CFFEX },
        { s_shfeVar,  (r_int32)(sizeof(s_shfeVar)/sizeof(s_shfeVar[0])),      "SF",  tkq::SecurityType::MARKET_SHFE  },
        { s_dceVar,   (r_int32)(sizeof(s_dceVar)/sizeof(s_dceVar[0])),        "DF",  tkq::SecurityType::MARKET_DCE   },
        { s_czceVar,  (r_int32)(sizeof(s_czceVar)/sizeof(s_czceVar[0])),      "ZF",  tkq::SecurityType::MARKET_CZCE  },
        { s_ineVar,   (r_int32)(sizeof(s_ineVar)/sizeof(s_ineVar[0])),        "INE", tkq::SecurityType::MARKET_INE   },
        { s_gfexVar,  (r_int32)(sizeof(s_gfexVar)/sizeof(s_gfexVar[0])),      "GF",  tkq::SecurityType::MARKET_GFEX  },
    };

    // 品种基础价格表 (用于假价格生成)
    static double s_varBasePrice(const QString& exchange, const QString& variety)
    {
        for (const FakeVarSet& vs : s_fakeVarSets)
        {
            if (exchange != QString::fromLatin1(vs.exchange)) continue;
            for (r_int32 i = 0; i < vs.count; ++i)
            {
                if (variety == QString::fromLatin1(vs.items[i].code))
                    return vs.items[i].basePrice;
            }
        }
        return 1000.0;
    }

    void CHpfStockListTable::loadFakeFutures(const QString& exchange, r_int32 nVarietyIndex)
    {
        QSharedPointer<CHpfStockListTableModel> pModel = model();
        if (!pModel) return;

        m_bFakeFutureMode = true;
        m_bWatchlistMode = false;

        // 查找对应交易所的品种集
        const FakeVarSet* pVarSet = nullptr;
        for (const FakeVarSet& vs : s_fakeVarSets)
        {
            if (exchange == QString::fromLatin1(vs.exchange))
            {
                pVarSet = &vs;
                break;
            }
        }
        if (!pVarSet) return;

        // 品种过滤: nVarietyIndex >= 0 时只显示该品种
        r_int32 nVarStart = (nVarietyIndex >= 0 && nVarietyIndex < pVarSet->count) ? nVarietyIndex : 0;
        r_int32 nVarEnd   = (nVarietyIndex >= 0 && nVarietyIndex < pVarSet->count) ? nVarietyIndex + 1 : pVarSet->count;

        // 合约月份 (当前年+下年, 1-12月)
        static const char* s_months[] = {"2501", "2502", "2503", "2504", "2505", "2506"};
        const r_int32 nMonthCount = 6;

        QRandomGenerator rng(QTime::currentTime().msec());

        QList<tkb::IBaseTableDataQtr> dataList;
        r_int32 nSeq = 0;
        for (r_int32 v = nVarStart; v < nVarEnd; ++v)
        {
            const FakeVariety& var = pVarSet->items[v];
            for (r_int32 m = 0; m < nMonthCount; ++m)
            {
                // 跳过部分非主力远月合约 (减少数据量)
                if (m >= 3 && (v % 3 != 0)) break;

                QString qsCode = QString::fromLatin1(var.code) + QString::fromLatin1(s_months[m]);
                QString qsName = QString::fromUtf8(var.name) + QStringLiteral(" ") + QString::fromLatin1(s_months[m]);

                // 创建假合约详情
                tks::CStockInstrumentDetailPtr ptrIns = boost::make_shared<tks::CStockInstrumentDetail>();
                ptrIns->m_stock.m_strExchangeID = exchange.toStdString();
                ptrIns->m_stock.m_strInstrumentID = qsCode.toStdString();
                ptrIns->m_stock.m_strInstrumentName = qsName.toUtf8().toStdString();

                // 设置 SecurityType
                tkq::SecurityType secType;
                secType.setMajorKind(tkq::SecurityType::MAJOR_KIND_FUTURE);
                secType.setMarket(pVarSet->market);
                ptrIns->m_stock.m_uSecurityID = secType.value();

                // 涨跌停价 (假数据: 基础价 ±10%)
                double dBase = var.basePrice;
                ptrIns->m_dLimitUpPrice = dBase * 1.10;
                ptrIns->m_dLimitDownPrice = dBase * 0.90;
                ptrIns->m_dPrevClosePrice = dBase;
                ptrIns->m_nPrecision = 100;

                // 创建数据行
                CHpfStockListDataQtr qData = QSharedPointer<CHpfStockListData>::create();
                qData->m_qsCode = qsCode;
                qData->m_qsName = qsName;
                qData->m_pInstrument = ptrIns;

                // 假价格: 基础价 ±随机波动
                double dRate = (rng.bounded(1000) - 500) / 100.0;  // -5.00 ~ +5.00
                double dLastPrice = dBase * (1.0 + dRate / 100.0);
                double dUpDown = dLastPrice - dBase;

                qData->m_dLastPrice = dLastPrice;
                qData->m_dUpDownRate = dRate;
                qData->m_dUpDown = dUpDown;
                qData->m_dOpen = dBase * (1.0 + (rng.bounded(200) - 100) / 10000.0);
                qData->m_dHighest = dLastPrice * 1.02;
                qData->m_dLowest = dLastPrice * 0.98;
                qData->m_dVolume = rng.bounded(50000) + 1000;
                qData->m_dAmount = dLastPrice * (rng.bounded(50000) + 1000) * 10;
                qData->snapshotDisplay();

                qData->m_nAddSeq = nSeq++;
                dataList.append(qData);
            }
        }

        setUpdatesEnabled(false);
        pModel->reloadData(dataList);
        pModel->enableAllDualDisplay(true);
        if (m_pFlashDelegate) m_pFlashDelegate->clear();

        // 构建 stockHash → 行号索引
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

        adjustColumnWidth();
        setUpdatesEnabled(true);
        recalcAndUpdate(size());
        update();

        // 启动假价格定时器 (3秒)
        if (!m_pFakeTimer)
        {
            m_pFakeTimer = new QTimer(this);
            m_pFakeTimer->setInterval(3000);
            connect(m_pFakeTimer, &QTimer::timeout, this, &CHpfStockListTable::onFakePriceTick);
        }
        m_pFakeTimer->start();
    }

    void CHpfStockListTable::onFakePriceTick()
    {
        if (!m_bFakeFutureMode) return;

        QSharedPointer<CHpfStockListTableModel> pModel = model();
        if (!pModel) return;

        QRandomGenerator rng(QTime::currentTime().msec());

        r_int32 nRowCount = pModel->rowCount();
        for (r_int32 i = 0; i < nRowCount; ++i)
        {
            tkb::IBaseTableDataQtr qData = pModel->getDataByIndex(i);
            CHpfStockListData* pData = dynamic_cast<CHpfStockListData*>(qData.data());
            if (!pData || !pData->m_pInstrument) continue;

            // 在当前价格基础上微小变动
            double dCurPrice = pData->m_dLastPrice.live();
            if (dCurPrice <= 0) continue;

            double dChange = dCurPrice * (rng.bounded(20) - 10) / 10000.0;  // ±0.1%
            double dNewPrice = dCurPrice + dChange;
            double dBase = pData->m_pInstrument->m_dPrevClosePrice;
            double dNewRate = (dNewPrice - dBase) / dBase * 100.0;
            double dNewUpDown = dNewPrice - dBase;

            pData->m_dLastPrice = dNewPrice;
            pData->m_dUpDownRate = dNewRate;
            pData->m_dUpDown = dNewUpDown;
            pData->m_dHighest = qMax(pData->m_dHighest.live(), dNewPrice);
            pData->m_dLowest = qMin(pData->m_dLowest.live(), dNewPrice);
        }

        // 由基类 onRefreshTick → snapshotDisplay + updateColumns 完成重绘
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
            deliverEvent(tkb::EVT_QUOTE_SNAPSHOT_TRUN_DETAIL, -1, uKey);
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

        // 比较 live (onPriceChanged 写) vs display (上次快照) → 闪烁
        for (r_int32 nRow = 0; nRow < nRowCount; ++nRow)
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
            m_pFlashTimer->setInterval(50);
            connect(m_pFlashTimer, &QTimer::timeout, this, &CHpfStockListTable::onFlashTick);
        }
        if (bAnyFlash && m_pFlashTimer && !m_pFlashTimer->isActive())
            m_pFlashTimer->start();
    }

    void CHpfStockListTable::showEvent(QShowEvent* e)
    {
        // 变为可见时恢复定时器 (不可见时已暂停)
        if (m_pRefreshTimer && m_nRefreshInterval > 0 && !m_pRefreshTimer->isActive())
            m_pRefreshTimer->start();
        QWidget::showEvent(e);
    }

    void CHpfStockListTable::hideEvent(QHideEvent* e)
    {
        // 不可见时暂停定时器, 避免无意义的数据遍历和重绘
        if (m_pRefreshTimer)
            m_pRefreshTimer->stop();
        QWidget::hideEvent(e);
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
