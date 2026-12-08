#include "CHpfFutureListTable.h"
#include "CHpfFutureListTableModel.h"

#include <algorithm>
#include <functional>

#include <QFontMetrics>
#include <QPointer>
#include <QtWidgets/QMenu>

#include <QSet>

#include <QtAwesome/QtAwesome.h>

#include <utils/Log/CLogCenter.h>
#include <QDebug>
#include <DataCenter/CInstrumentCenter.h>
#include <DataCenter/CQuotePriceCenter.h>
#include <Client/ClientManager/CClientManager.h>
#include <DataCenter/CWatchlistManager.h>
#include <Env/CUserSettings.h>
#include <Quote/tks_QuoteStructs.h>
#include <quoter/QuoteFunc.h>
#include <quoter/SecurityCategory.h>
#include <quoter/SecurityClassifier.h>
#include <quoter/QuoteMeta.h>
#include <UiResource/CQtAwesomeHelper.h>
#include <UiResource/CThemeManager.h>
#include <QWidget/BaseTable/CFlashDelegate.h>
#include <QWidget/BaseTable/CHpfTableBody.h>
#include <QWidget/BaseTable/CTableDef.h>
#include <utils/Func/CMathex.h>
#include <utils/Func/strings.h>

namespace tkc
{
    static const QString kSecQuote     = "quote";
    static const QString kKeyRefreshMs = "refreshIntervalMs";

    // 品种代码定义 (期货 + 期权, 与 CQuoteStockListPanel 保持一致)
    // isOption=false: 期货, 匹配代码 = 品种 + 数字 (如 IF2401)
    // isOption=true: 期权, 匹配代码 = 品种 + 数字 + C/P (如 IF2401C4000)
    struct VarietyCode { const char* code; bool isOption; };
    static const VarietyCode s_cffexCodes[] = {
        {"IF",false},{"IH",false},{"IC",false},{"IM",false},{"T",false},{"TF",false},{"TS",false},{"TL",false},
        {"IO",true},{"HO",true},{"MO",true},
    };
    static const VarietyCode s_shfeCodes[] = {
        {"CU",false},{"AL",false},{"ZN",false},{"PB",false},{"NI",false},{"SN",false},{"AU",false},{"AG",false},
        {"RB",false},{"HC",false},{"SS",false},{"FU",false},{"BU",false},{"RU",false},{"SP",false},{"AO",false},{"BR",false},
        {"WR",false},{"AD",false},{"OP",false},
        {"CU",true},{"AL",true},{"ZN",true},{"AU",true},{"AG",true},{"RB",true},{"RU",true},{"SN",true},{"NI",true},
        {"PB",true},{"HC",true},{"SS",true},{"BU",true},{"FU",true},{"SP",true},{"AO",true},{"BR",true},
        {"AD",true},{"OP",true},
    };
    static const VarietyCode s_dceCodes[] = {
        {"A",false},{"M",false},{"Y",false},{"P",false},{"C",false},{"CS",false},{"JD",false},{"L",false},{"V",false},
        {"PP",false},{"J",false},{"JM",false},{"I",false},{"EG",false},{"EB",false},{"PG",false},{"LH",false},{"B",false},{"RR",false},
        {"LG",false},{"FB",false},{"BB",false},{"BZ",false},
        {"M",true},{"C",true},{"A",true},{"P",true},{"Y",true},{"PP",true},{"L",true},{"V",true},{"PG",true},
        {"J",true},{"JM",true},{"I",true},{"CS",true},{"JD",true},{"EB",true},{"EG",true},{"LH",true},{"B",true},
        {"LG",true},{"BZ",true},
    };
    static const VarietyCode s_czceCodes[] = {
        {"SR",false},{"CF",false},{"TA",false},{"MA",false},{"OI",false},{"RM",false},{"SF",false},{"SM",false},
        {"FG",false},{"AP",false},{"CJ",false},{"UR",false},{"SA",false},{"PF",false},{"SH",false},{"CY",false},{"PK",false},{"PX",false},
        {"ZC",false},{"PM",false},{"RI",false},{"PR",false},{"WH",false},{"JR",false},{"RS",false},{"SO",false},{"PL",false},{"LR",false},
        {"SR",true},{"CF",true},{"TA",true},{"MA",true},{"OI",true},{"RM",true},{"SF",true},{"SM",true},
        {"FG",true},{"AP",true},{"CJ",true},{"UR",true},{"SA",true},{"PF",true},{"SH",true},
        {"PK",true},{"PX",true},
        {"ZC",true},{"PL",true},{"PR",true},{"SO",true},
    };
    static const VarietyCode s_ineCodes[] = {
        {"SC",false},{"LU",false},{"BC",false},{"NR",false},{"EC",false},
        {"SC",true},{"LU",true},{"BC",true},{"NR",true},
    };
    static const VarietyCode s_gfexCodes[] = {
        {"SI",false},{"LC",false},{"PD",false},{"PT",false},{"PS",false},{"LI",false},
        {"SI",true},{"LC",true},{"PD",true},{"PT",true},{"PS",true},{"LI",true},
    };

    struct FutureVarSet { const VarietyCode* entries; r_int32 count; };
    static const FutureVarSet s_futureVarSets[] = {
        { s_cffexCodes, (r_int32)(sizeof(s_cffexCodes)/sizeof(s_cffexCodes[0])) },
        { s_shfeCodes,  (r_int32)(sizeof(s_shfeCodes)/sizeof(s_shfeCodes[0]))  },
        { s_dceCodes,   (r_int32)(sizeof(s_dceCodes)/sizeof(s_dceCodes[0]))    },
        { s_czceCodes,  (r_int32)(sizeof(s_czceCodes)/sizeof(s_czceCodes[0]))  },
        { s_ineCodes,   (r_int32)(sizeof(s_ineCodes)/sizeof(s_ineCodes[0]))    },
        { s_gfexCodes,  (r_int32)(sizeof(s_gfexCodes)/sizeof(s_gfexCodes[0]))  },
    };
    static const char* s_futureExchanges[] = { "IF", "SF", "DF", "ZF", "INE", "GF" };

    /************************************************************************/
    /* class CHpfFutureListTable                                            */
    /************************************************************************/
    CHpfFutureListTable::CHpfFutureListTable(r_int32 nID, QWidget* parent, tkb::ETableFlags flags)
        : tkb::CHpfTable(nID, parent, flags)
        , m_nFutureVarietyIndex(-1)
        , m_pFlashTimer(nullptr)
    {
        setBackgroundColor(tkb::CLR_WIDGET_Quote);
        setPartBackgroundColor(TP_COUNT, tkb::CLR_WIDGET_Quote);

        setTableModel(QSharedPointer<CHpfFutureListTableModel>::create());

        // 最新价闪烁
        if (m_body)
        {
            m_pFlashDelegate = QSharedPointer<tkb::CFlashDelegate>::create(IDC_F_LastPrice, m_body);
            tkb::CHpfTableBodyColumn* pCol = m_body->getColumnByIndex(IDC_F_LastPrice);
            if (pCol)
                pCol->setDelegate(m_pFlashDelegate);
        }

        r_int32 nInterval = loadRefreshInterval();
        setRefreshInterval(nInterval);

        m_settingsConn = tksc::CUserSettings::instance()->settingChanged.connect(
            [this](const QString& section, const QString& key) {
                if (section != kSecQuote || key != kKeyRefreshMs)
                    return;
                QPointer<CHpfFutureListTable> pThis(this);
                if (!pThis) return;
                QMetaObject::invokeMethod(pThis, [pThis]() {
                    if (pThis)
                        pThis->setRefreshInterval(pThis->loadRefreshInterval());
                }, Qt::QueuedConnection);
            });
    }

    CHpfFutureListTable::~CHpfFutureListTable()
    {
        if (m_pFlashTimer)
        {
            m_pFlashTimer->stop();
            delete m_pFlashTimer;
        }
    }

    r_int32 CHpfFutureListTable::loadRefreshInterval() const
    {
        r_int32 nMs = tksc::CUserSettings::instance()->getInt(kSecQuote, kKeyRefreshMs, 3000);
        return qMax(1000, nMs);
    }

    CHpfFutureListDataQtr CHpfFutureListTable::getDataByKey(const QString& qsKey) const
    {
        QSharedPointer<CHpfFutureListTableModel> pModel = model();
        TK_NULL(pModel, CHpfFutureListDataQtr());
        return qSharedPointerCast<CHpfFutureListData>(pModel->getDataByKey(qsKey));
    }

    CHpfFutureListDataQtr CHpfFutureListTable::getDataByIndex(r_int32 nRowIndex) const
    {
        QSharedPointer<CHpfFutureListTableModel> pModel = model();
        TK_NULL(pModel, CHpfFutureListDataQtr());
        return qSharedPointerCast<CHpfFutureListData>(pModel->getDataByIndex(nRowIndex));
    }

    void CHpfFutureListTable::setTableModel(QSharedPointer<CHpfFutureListTableModel> pModel)
    {
        tkb::CHpfTable::setTableModel(pModel);

        if (m_body)
        {
            m_body->setContextMenuPolicy(Qt::CustomContextMenu);
            QObject::connect(m_body, &QWidget::customContextMenuRequested,
                             this, &CHpfFutureListTable::onContextMenu);
        }

        // 期货合约列表变更: 重新加载
        m_futureInstrumentsConn = tkd::CInstrumentCenter::instance()->connectFutureInstrumentsChanged(
            [this]() {
                QPointer<CHpfFutureListTable> pThis(this);
                if (!pThis) return;
                QMetaObject::invokeMethod(pThis, [pThis]() {
                    if (pThis)
                    {
                        pThis->m_columnWidthCache.clear();  // 合约变更, 列宽缓存失效
                        pThis->loadFutureInstruments(pThis->m_strFutureExchange, pThis->m_nFutureVarietyIndex);
                    }
                }, Qt::QueuedConnection);
            });

        // 订阅期货价格变更
        m_futurePriceConn = tkd::CQuotePriceCenter::instance()->connectFuturePriceChanged(
            [this](const std::vector<tks::CFutureInstrumentPricePtr>& prices) {
                QPointer<CHpfFutureListTable> pThis(this);
                if (!pThis) return;
                std::vector<tks::CFutureInstrumentPricePtr> pricesCopy = prices;
                QMetaObject::invokeMethod(pThis, [pThis, pricesCopy]() {
                    if (pThis && pThis->isVisible())
                        pThis->onFuturePriceChanged(pricesCopy);
                }, Qt::QueuedConnection);
            });
    }

    bool CHpfFutureListTable::matchVariety(const QString& qsCode, const QString& qsPrefix)
    {
        if (!qsCode.startsWith(qsPrefix, Qt::CaseInsensitive))
            return false;
        // 修复短前缀误匹配: 合约代码格式 = 品种字母 + 数字(年月)
        // "T" 不应匹配 "TF...", "C" 不应匹配 "CS..."
        r_int32 nPrefixLen = qsPrefix.length();
        if (nPrefixLen < qsCode.length())
        {
            QChar chNext = qsCode[nPrefixLen];
            if (!chNext.isDigit())
                return false;
        }
        return true;
    }

    void CHpfFutureListTable::detectUnknownVarieties(const QString& exchange, r_int32 nExchIdx,
        boost::shared_ptr<const std::vector<tks::CFutureInstrumentDetailPtr> > futures)
    {
        if (nExchIdx < 0 || !futures || futures->empty())
            return;

        // 构建当前交易所已知品种代码集合 (统一大写)
        QSet<QString> knownCodes;
        const FutureVarSet& varSet = s_futureVarSets[nExchIdx];
        for (r_int32 i = 0; i < varSet.count; ++i)
            knownCodes.insert(QString::fromLatin1(varSet.entries[i].code).toUpper());

        // 静态集合: 记录已提示过的未知品种, 避免重复提示
        static QSet<QString> s_notifiedUnknowns;

        // 收集本次发现的未知品种
        QStringList newUnknowns;

        // CZCE 期权品种代码格式: 基础品种 + C/P (如 SRC=SR认购, SRP=SR认沽)
        // CZCE 标志已废弃 (品种分类统一用 _o 后缀)

        for (const tks::CFutureInstrumentDetailPtr& ptrFut : *futures)
        {
            if (!ptrFut) continue;
            // 交易所已在 getFutureInstrumentsByExchange 中预过滤

            // 跳过期权/套利合约 (用 SecurityCategory 分类, 不在表格做字符串匹配)
            if (tkq::isFutureOption(ptrFut->m_stock.m_uSecurityID) ||
                tkq::isFutureSpread(ptrFut->m_stock.m_uSecurityID))
                continue;

            // 直接使用服务端返回的品种代码字段
            QString qsVariety = QString::fromStdString(ptrFut->m_strVarietyCode).toUpper();
            if (qsVariety.isEmpty())
            {
                QString qsCode = tkb::sToQs(ptrFut->m_stock.m_strInstrumentID);
                qDebug() << "[FUTURE] variety code empty: exchange=" << exchange
                         << "code=" << qsCode
                         << "name=" << tkb::sToQs(ptrFut->m_strVarietyName);
                continue;
            }

            // 归一化品种代码: 去除服务端附加的后缀 (大小写不敏感)
            // _o/_O: 期权后缀 (SHFE/DCE/INE/GFEX), 如 cu_o → CU
            // _F/_f: 远期合约后缀, 如 L_F → L
            // _TAS: 结算价交易, 如 SC_TAS → SC
            QString qsNormalized = qsVariety;
            if (qsNormalized.endsWith("_o", Qt::CaseInsensitive))
                qsNormalized.chop(2);
            else if (qsNormalized.endsWith("_f", Qt::CaseInsensitive))
                qsNormalized.chop(2);
            else if (qsNormalized.endsWith("_TAS", Qt::CaseInsensitive))
                qsNormalized.chop(4);

            // 不在已知品种定义中, 且尚未提示过
            if (!knownCodes.contains(qsNormalized) && !s_notifiedUnknowns.contains(qsVariety))
            {
                s_notifiedUnknowns.insert(qsVariety);
                newUnknowns << qsVariety;
                qDebug() << "[FUTURE] unknown variety: exchange=" << exchange
                         << "variety=" << qsVariety
                         << "normalized=" << qsNormalized
                         << "code=" << tkb::sToQs(ptrFut->m_stock.m_strInstrumentID);
            }
        }

        if (!newUnknowns.isEmpty())
        {
            QString qsMsg = QString("发现未归类的品种代码: %1 (交易所: %2)")
                .arg(newUnknowns.join(", "), exchange);
            tksc::CClientManager::instance()->notifyStatusMessage(
                qsMsg.toStdString(), 1, tksc::MSG_CAT_QUOTE);  // severity=1 (警告)
        }
    }

    CHpfFutureListDataQtr CHpfFutureListTable::getOrCreateListData()
    {
        if (!m_recycledData.isEmpty())
            return m_recycledData.takeFirst();
        return QSharedPointer<CHpfFutureListData>::create();
    }

    void CHpfFutureListTable::loadFutureInstruments(const QString& exchange, r_int32 nVarietyIndex,
                                                     const QString& qsSpreadFilter)
    {
        QSharedPointer<CHpfFutureListTableModel> pModel = model();
        if (!pModel) return;

        // 回收旧数据到对象池 (避免重新分配 CHpfFutureListData + DualDouble 堆内存)
        QList<tkb::IBaseTableDataQtr> oldDatas = pModel->takeAllDatas();
        for (const tkb::IBaseTableDataQtr& qData : oldDatas)
        {
            CHpfFutureListDataQtr qFuture = qSharedPointerCast<CHpfFutureListData>(qData);
            if (qFuture)
                m_recycledData.append(qFuture);
        }

        m_strFutureExchange = exchange;
        m_nFutureVarietyIndex = nVarietyIndex;

        // 查找对应交易所索引
        r_int32 nExchIdx = -1;
        for (r_int32 i = 0; i < 6; ++i)
        {
            if (exchange == QString::fromLatin1(s_futureExchanges[i]))
            {
                nExchIdx = i;
                break;
            }
        }

        // 品种过滤
        QString qsVarietyFilter;
        bool bVarietyIsOption = false;
        bool bFilterFuturesOnly = (nVarietyIndex == FVF_FUTURE);
        bool bFilterOptionsOnly = (nVarietyIndex == FVF_FUTURE_OPTION);
        bool bFilterSpreadsOnly = (nVarietyIndex == FVF_SPREAD);
        if (nExchIdx >= 0 && nVarietyIndex >= 0 && nVarietyIndex < s_futureVarSets[nExchIdx].count)
        {
            qsVarietyFilter = QString::fromLatin1(s_futureVarSets[nExchIdx].entries[nVarietyIndex].code);
            bVarietyIsOption = s_futureVarSets[nExchIdx].entries[nVarietyIndex].isOption;
        }

        // 从 CInstrumentCenter 获取期货合约 (按交易所预分桶, 无需遍历全部交易所)
        const std::string& strExch = exchange.toStdString();
        boost::shared_ptr<const std::vector<tks::CFutureInstrumentDetailPtr> > futures =
            tkd::CInstrumentCenter::instance()->getFutureInstrumentsByExchange(strExch);

        QList<tkb::IBaseTableDataQtr> dataList;
        r_int32 nSeq = 0;

        if (futures && !futures->empty())
        {
            dataList.reserve(static_cast<r_int32>(futures->size()));

            for (const tks::CFutureInstrumentDetailPtr& ptrFut : *futures)
            {
                if (!ptrFut) continue;
                // 交易所已在 getFutureInstrumentsByExchange 中预过滤

                // 用已缓存的 m_uSecurityID 判断期权/套利, 避免重复 classify
                bool bIsOption = tkq::isFutureOption(ptrFut->m_stock.m_uSecurityID);

                const std::string& strInstCode = ptrFut->m_stock.m_strInstrumentID;
                bool bIsSpread = tkq::isFutureSpread(ptrFut->m_stock.m_uSecurityID);
                // 套利品种码用于子过滤
                const QString qsVarCode = QString::fromStdString(ptrFut->m_strVarietyCode).toUpper();

                // 套利合约: 仅 FVF_SPREAD 模式显示, 其他模式一律跳过
                if (bIsSpread)
                {
                    if (!bFilterSpreadsOnly)
                        continue;
                    // 按套利品种过滤
                    if (!qsSpreadFilter.isEmpty())
                    {
                        if (qsVarCode != qsSpreadFilter.toUpper())
                            continue;
                    }

                    CHpfFutureListDataQtr qData = getOrCreateListData();
                    qData->m_qsCode = QString::fromStdString(strInstCode);
                    qData->m_qsName = QString::fromStdString(ptrFut->m_stock.m_strInstrumentName);
                    qData->m_pInstrument = ptrFut;
                    qData->m_nAddSeq = nSeq++;
                    qData->computeKey();
                    dataList.append(qData);
                    continue;
                }

                // 套利模式下的非套利合约: 跳过
                if (bFilterSpreadsOnly)
                    continue;

                // 全部期货 / 全部期权 过滤 (用缓存的 m_uSecurityID)
                if (bFilterFuturesOnly && bIsOption)
                    continue;
                if (bFilterOptionsOnly && !bIsOption)
                    continue;

                // 按品种过滤
                if (!qsVarietyFilter.isEmpty())
                {
                    QString qsInstCode = QString::fromStdString(strInstCode);
                    if (bVarietyIsOption)
                    {
                        if (!qsInstCode.startsWith(qsVarietyFilter, Qt::CaseInsensitive) || !bIsOption)
                            continue;
                    }
                    else
                    {
                        if (!matchVariety(qsInstCode, qsVarietyFilter) || bIsOption)
                            continue;
                    }
                }

                CHpfFutureListDataQtr qData = getOrCreateListData();
                qData->m_qsCode = QString::fromStdString(strInstCode);
                qData->m_qsName = QString::fromStdString(ptrFut->m_stock.m_strInstrumentName);
                qData->m_pInstrument = ptrFut;
                qData->m_nAddSeq = nSeq++;
                qData->computeKey();
                dataList.append(qData);
            }
        }

        setUpdatesEnabled(false);
        pModel->reloadData(dataList);
        if (m_pFlashDelegate) m_pFlashDelegate->clear();

#ifndef NDEBUG
        // 未知品种检测: 仅 Debug 构建执行 (Release 跳过以减少 O(N) 遍历)
        detectUnknownVarieties(exchange, nExchIdx, futures);
#endif

        // 合并 O(rows) 遍历: enableDualDisplay + hash索引 + 缓存价格 + snapshotDisplay
        m_rowIndexByHash.clear();
        m_rowIndexByHash.reserve(pModel->rowCount());
        tkd::CQuotePriceCenter* pPriceCenter = tkd::CQuotePriceCenter::instance();
        for (r_int32 i = 0; i < pModel->rowCount(); ++i)
        {
            tkb::IBaseTableDataQtr qData = pModel->getDataByIndex(i);
            CHpfFutureListData* pData = dynamic_cast<CHpfFutureListData*>(qData.data());
            if (!pData || !pData->m_pInstrument) continue;

            // 合并自 enableAllDualDisplay (幂等: 回收对象已开启则 no-op)
            qData->enableDualDisplay(true);

            // 重置价格字段 (回收对象可能有旧值)
            pData->m_dLastPrice.setLive(0.0);
            pData->m_dUpDownRate.setLive(0.0);
            pData->m_dUpDown.setLive(0.0);
            pData->m_dVolume.setLive(0.0);
            pData->m_dAmount.setLive(0.0);
            pData->m_dOpenInterest.setLive(0.0);
            pData->m_dSettlement.setLive(0.0);
            pData->m_dPreSettlement.setLive(0.0);

            r_uint64 uKey = tkq::stockHash(pData->m_pInstrument->m_stock.m_strExchangeID,
                                           pData->m_pInstrument->m_stock.m_strInstrumentID);
            m_rowIndexByHash[uKey] = i;

            // 缓存价格查找 + 字段拷贝
            tks::CFutureInstrumentPricePtr ptrPrice = pPriceCenter->getFuturePrice(uKey);
            if (ptrPrice)
            {
                pData->m_dLastPrice     = ptrPrice->m_dLastPrice;
                pData->m_dUpDownRate    = ptrPrice->m_dUpDownRate;
                pData->m_dUpDown        = ptrPrice->m_dUpDown;
                pData->m_dVolume        = ptrPrice->m_dVolume;
                pData->m_dAmount        = ptrPrice->m_dAmount;
                pData->m_dOpenInterest  = ptrPrice->m_dOpenInterest;
                pData->m_dSettlement    = ptrPrice->m_dSettlementPrice;
                pData->m_dPreSettlement = ptrPrice->m_dPreSettlementPrice;
            }

            // 同步 display 字段
            if (qData) qData->snapshotDisplay();
        }

        // 按 交易所+品种 缓存列宽: 同一交易所的期货/期权名称长度不同, 需分别缓存
        QString sCacheKey = exchange + QStringLiteral("_%1").arg(nVarietyIndex);
        auto it = m_columnWidthCache.find(sCacheKey);
        if (it != m_columnWidthCache.end())
        {
            const QVector<r_int32>& widths = it.value();
            for (r_int32 i = 0; i < widths.size(); ++i)
                updateColumnWidth(i, widths[i]);
            applyColumnLayout();
        }
        else
        {
            adjustColumnWidth();
            QSharedPointer<CHpfFutureListTableModel> pModel2 = model();
            if (pModel2)
            {
                QVector<r_int32> widths(pModel2->columnCount());
                for (r_int32 i = 0; i < pModel2->columnCount(); ++i)
                    widths[i] = columnWidth(i);
                m_columnWidthCache[sCacheKey] = std::move(widths);
            }
        }
        setUpdatesEnabled(true);
        resetScrollBar(size());
        update();
    }

    void CHpfFutureListTable::applyCachedPrices()
    {
        QSharedPointer<CHpfFutureListTableModel> pModel = model();
        if (!pModel) return;

        tkd::CQuotePriceCenter* pPriceCenter = tkd::CQuotePriceCenter::instance();
        if (!pPriceCenter) return;

        // [DEBUG] 打印前5行的价格查找结果
        r_int32 nDbgHit = 0, nDbgMiss = 0;

        for (r_int32 i = 0; i < pModel->rowCount(); ++i)
        {
            tkb::IBaseTableDataQtr qData = pModel->getDataByIndex(i);
            CHpfFutureListData* pData = dynamic_cast<CHpfFutureListData*>(qData.data());
            if (!pData || !pData->m_pInstrument) continue;

            r_uint64 uKey = tkq::stockHash(pData->m_pInstrument->m_stock.m_strExchangeID,
                                           pData->m_pInstrument->m_stock.m_strInstrumentID);
            tks::CFutureInstrumentPricePtr ptrPrice = pPriceCenter->getFuturePrice(uKey);

            // [DEBUG] 前5个有价格 + 前5个无价格
            if (ptrPrice && nDbgHit < 5)
            {
                qDebug("[FUT_TBL] HIT row=%d exch=%s code=%s last=%.2f preSettle=%.2f rate=%.2f",
                       i, pData->m_pInstrument->m_stock.m_strExchangeID.c_str(),
                       pData->m_pInstrument->m_stock.m_strInstrumentID.c_str(),
                       ptrPrice->m_dLastPrice, ptrPrice->m_dPreSettlementPrice,
                       ptrPrice->m_dUpDownRate);
                ++nDbgHit;
            }
            else if (!ptrPrice && nDbgMiss < 5)
            {
                qDebug("[FUT_TBL] MISS row=%d exch=%s code=%s key=%llu",
                       i, pData->m_pInstrument->m_stock.m_strExchangeID.c_str(),
                       pData->m_pInstrument->m_stock.m_strInstrumentID.c_str(),
                       (unsigned long long)uKey);
                ++nDbgMiss;
            }

            if (!ptrPrice) continue;

            pData->m_dLastPrice     = ptrPrice->m_dLastPrice;
            pData->m_dUpDownRate    = ptrPrice->m_dUpDownRate;
            pData->m_dUpDown        = ptrPrice->m_dUpDown;
            pData->m_dVolume        = ptrPrice->m_dVolume;
            pData->m_dAmount        = ptrPrice->m_dAmount;
            pData->m_dOpenInterest  = ptrPrice->m_dOpenInterest;
            pData->m_dSettlement    = ptrPrice->m_dSettlementPrice;
            pData->m_dPreSettlement = ptrPrice->m_dPreSettlementPrice;
        }

        qDebug("[FUT_TBL] applyCachedPrices done, rows=%d priceCenterCount=%d",
               pModel->rowCount(), pPriceCenter->getFuturePriceCount());
    }

    void CHpfFutureListTable::onFuturePriceChanged(const std::vector<tks::CFutureInstrumentPricePtr>& prices)
    {
        QSharedPointer<CHpfFutureListTableModel> pModel = model();
        if (!pModel) return;

        for (size_t i = 0; i < prices.size(); ++i)
        {
            const tks::CFutureInstrumentPricePtr& ptrPrice = prices[i];
            if (!ptrPrice) continue;

            r_uint64 uKey = tkq::stockHash(ptrPrice->m_stock.m_strExchangeID,
                                           ptrPrice->m_stock.m_strInstrumentID);
            QHash<r_uint64, r_int32>::iterator it = m_rowIndexByHash.find(uKey);
            if (it == m_rowIndexByHash.end())
                continue;

            r_int32 nRow = it.value();
            tkb::IBaseTableDataQtr qData = pModel->getDataByIndex(nRow);
            CHpfFutureListData* pData = dynamic_cast<CHpfFutureListData*>(qData.data());
            if (!pData) continue;

            pData->m_dLastPrice     = ptrPrice->m_dLastPrice;
            pData->m_dUpDownRate    = ptrPrice->m_dUpDownRate;
            pData->m_dUpDown        = ptrPrice->m_dUpDown;
            pData->m_dVolume        = ptrPrice->m_dVolume;
            pData->m_dAmount        = ptrPrice->m_dAmount;
            pData->m_dOpenInterest  = ptrPrice->m_dOpenInterest;
            pData->m_dSettlement    = ptrPrice->m_dSettlementPrice;
            pData->m_dPreSettlement = ptrPrice->m_dPreSettlementPrice;
        }
        markDataDirty();
    }

    void CHpfFutureListTable::onContextMenu(const QPoint& pos)
    {
        QSharedPointer<CHpfFutureListTableModel> pModel = model();
        if (!pModel || !m_body) return;

        r_int32 nRow = m_body->yToRowIndex(static_cast<r_int32>(pos.y()));
        if (nRow < 0 || nRow >= pModel->rowCount()) return;

        m_body->setSelectedRow(nRow);
        m_body->updateColumns();

        CHpfFutureListDataQtr pData = getDataByIndex(nRow);
        if (!pData || !pData->m_pInstrument) return;

        r_uint64 uKey = tkq::stockHash(pData->m_pInstrument->m_stock.m_strExchangeID,
                                       pData->m_pInstrument->m_stock.m_strInstrumentID);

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

        bool bInWatchlist = tkd::CWatchlistManager::instance()->contains(uKey);
        QAction* pActFav = menu.addAction(bInWatchlist ? QStringLiteral("移出自选") : QStringLiteral("加入自选"));
        pActFav->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid,
            bInWatchlist ? fa::fa_xmark : fa::fa_star, iconOpts));

        QAction* pActTradeRule = menu.addAction(QStringLiteral("T+0 交易"));
        pActTradeRule->setEnabled(false);
        pActTradeRule->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_bolt, iconOpts));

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

    void CHpfFutureListTable::adjustColumnWidth()
    {
        tkb::CHpfTable::adjustColumnWidth();

        QSharedPointer<CHpfFutureListTableModel> pModel = model();
        if (!pModel) return;

        QFontMetrics fm(TK_FNT(pModel->columnFont(IDC_F_LastPrice)));
        r_int32 nMinPriceWidth = fm.horizontalAdvance(QStringLiteral("1234.22"))
            + tkb::TABLE_COL_MINIMUM_MARGIN * 2 + pModel->borderWidth() * 2;

        for (r_int32 idx = IDC_F_LastPrice; idx <= IDC_F_PreSettlement; ++idx)
        {
            if (columnWidth(idx) < nMinPriceWidth)
                updateColumnWidth(idx, nMinPriceWidth);
        }
        applyColumnLayout();
    }

    void CHpfFutureListTable::onRefreshTick()
    {
        if (!isDataDirty())
            return;
        QSharedPointer<CHpfFutureListTableModel> pModel = model();
        if (!pModel || !m_pFlashDelegate || !m_body)
        {
            tkb::CHpfTable::onRefreshTick();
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
            CHpfFutureListData* pData = dynamic_cast<CHpfFutureListData*>(qData.data());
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

        tkb::CHpfTable::onRefreshTick();
        m_pFlashDelegate->tick();

        if (bAnyFlash && !m_pFlashTimer)
        {
            m_pFlashTimer = new QTimer(this);
            m_pFlashTimer->setInterval(350);
            connect(m_pFlashTimer, &QTimer::timeout, this, &CHpfFutureListTable::onFlashTick);
        }
        if (bAnyFlash && m_pFlashTimer && !m_pFlashTimer->isActive())
            m_pFlashTimer->start();
    }

    void CHpfFutureListTable::onFlashTick()
    {
        if (!m_pFlashDelegate)
            return;

        m_pFlashDelegate->tick();

        if (m_body)
            m_body->updateColumns();

        if (!m_pFlashDelegate->hasActiveFlash())
        {
            if (m_pFlashTimer)
                m_pFlashTimer->stop();
        }
    }
}
