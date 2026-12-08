#include "CQuoteRelatedListPanel.h"
#include "CComponentTable.h"
#include "CRelEtfTable.h"
#include <DataCenter/CInstrumentCenter.h>
#include <DataCenter/CQuotePriceCenter.h>
#include <Quote/tks_QuoteStructs.h>
#include <quoter/QuoteFunc.h>
#include <quoter/SecurityCategory.h>
#include <quoter/QuoteMeta.h>
#include <utils_ui/commonFunc.h>
#include <UiResource/CThemeManager.h>
#include <UiResource/CThemeDef.h>
#include <QWidget/BaseWidget/CWidget.h>
#include <QWidget/BaseWidget/CWidgetList.h>
#include <QWidget/BaseWidget/CStackedWidget.h>
#include <QWidget/BaseWidget/CToolButton.h>
#include <QWidget/BaseTable/CHpfTable.h>
#include <QWidget/BaseTable/CHpfTableModel.h>
#include <QWidget/BaseTable/CTableStruct.h>
#include <QWidget/BaseTable/CTableDef.h>
#include <UiEvent/eventDef.h>
#include <QPointer>

// tab 按钮ID
enum RelatedTabID
{
    ID_TAB_ETF_CONTRACTS = 1,
    ID_TAB_CONTRACT_ETFS = 2,
};

// 表格 ID (传给 CHpfRelatedTable 构造函数, 用于事件路由)
enum RelatedTableID
{
    ID_TABLE_ETF_CONTRACTS = 1,   // 成分股表格
    ID_TABLE_CONTRACT_ETFS = 2,   // 关联ETF表格
};

// 表格索引 (stackedLayout 中的位置 / fillTable 参数)
enum RelatedTableIndex
{
    IDX_TABLE_ETF_CONTRACTS = 0,  // 成分股
    IDX_TABLE_CONTRACT_ETFS = 1,  // 关联ETF
};

// UI 尺寸常量
static const r_int32 RELATED_TAB_BAR_HEIGHT   = 28;
static const r_int32 RELATED_NAME_EXTRA_WIDTH = 20;
// 名称列在两种表格中都是第1列
static const r_int32 RELATED_NAME_COLUMN      = 1;

// HPF 表格子类 — 暴露 protected setTableModel，统一配色
class CHpfRelatedTable : public tkb::CHpfTable
{
public:
    CHpfRelatedTable(r_int32 nID, QWidget* parent = nullptr,
        tkb::ETableFlags flags = tkb::TF_TOP_ROW_COMPLETE | tkb::TF_SHOW_PLACEHOLDER)
        : tkb::CHpfTable(nID, parent, flags)
    {
        setBackgroundColor(tkb::CLR_Quote_Canvas);
        setPartBackgroundColor(tkb::IBaseTable::TP_HEADER, tkb::CLR_Quote_Strip);
        setPartBackgroundColor(tkb::IBaseTable::TP_BODY, tkb::CLR_Quote_Canvas);
        if (m_pBodyWidgetList)
            m_pBodyWidgetList->setBackgroundColor(tkb::CLR_Quote_Canvas);
    }

    void setRelatedModel(QSharedPointer<tkb::CHpfTableModel> pModel)
    {
        setTableModel(pModel);
    }

    // 暴露 model 供外部查询行数据
    QSharedPointer<tkb::CHpfTableModel> relatedModel() const { return m_pModel; }

    void adjustColumnWidth() override
    {
        tkb::CHpfTable::adjustColumnWidth();

        // 名称列在自适应基础上额外加宽，避免长名称截断
        r_int32 nNameWidth = columnWidth(RELATED_NAME_COLUMN);
        if (nNameWidth > 0)
            updateColumnWidth(RELATED_NAME_COLUMN, nNameWidth + RELATED_NAME_EXTRA_WIDTH);

        applyColumnLayout();
    }
};

// CToolButton 子类：内部桥接 clicked → deliverEvent
class CDeliverTabButton : public tkb::CToolButton
{
public:
    CDeliverTabButton(r_int32 nID, QWidget* parent) : tkb::CToolButton(nID, parent)
    {
        connect(this, &QToolButton::clicked, this, [this](bool bChecked) {
            deliverEvent(tkb::EVT_PUSH_BUTTON_CLICKED, c_nID,
                         static_cast<r_uint64>(bChecked ? 1 : 0), text(), this);
        });
    }
};

namespace tkc
{
    /************************************************************************/
    /* class CQuoteRelatedListPanel                                         */
    /************************************************************************/
    CQuoteRelatedListPanel::CQuoteRelatedListPanel(QWidget* parent /*= nullptr*/)
        : tkb::IDockableWidget("关联品种", parent)
        , m_pBtnEtfContracts(nullptr)
        , m_pBtnContractEtfs(nullptr)
        , m_pEtfContractsTable(nullptr)
        , m_pContractEtfsTable(nullptr)
        , m_pEtfContractsModel(nullptr)
        , m_pContractEtfsModel(nullptr)
        , m_pStackedLayout(nullptr)
        , m_uCurrentKey(0)
        , m_bPendingFill(false)
    {
        createUi();

        // ETF 数据加载完成后刷新表格 (信号在网络线程触发, 转到 UI 线程执行)
        m_etfDataConn = tkd::CInstrumentCenter::instance()->connectETFDataChanged([this]() {
            QMetaObject::invokeMethod(this, [this]() {
                if (!isVisible() || m_uCurrentKey == 0 || !m_pStackedLayout)
                    return;
                m_bPendingFill = true;
                fillTable(m_pStackedLayout->currentIndex());
            }, Qt::QueuedConnection);
        });
    }

    CQuoteRelatedListPanel::~CQuoteRelatedListPanel()
    {
        m_etfDataConn.disconnect();
    }

    void CQuoteRelatedListPanel::showEvent(QShowEvent* e)
    {
        // 变为可见时如果有待刷新数据则立即填充
        if (m_bPendingFill && m_uCurrentKey != 0 && m_pStackedLayout)
        {
            m_bPendingFill = false;
            fillTable(m_pStackedLayout->currentIndex());
        }
        QWidget::showEvent(e);
    }

    void CQuoteRelatedListPanel::setStock(r_uint64 uKey)
    {
        setVisible(true);  // 恢复面板可见 (期货模式下被 hideForNonStock 隐藏)
        m_uCurrentKey = uKey;

        tkd::CInstrumentCenter* pCenter = tkd::CInstrumentCenter::instance();
        if (!pCenter)
        {
            fillTable(IDX_TABLE_ETF_CONTRACTS);
            fillTable(IDX_TABLE_CONTRACT_ETFS);
            return;
        }

        tks::CStockInstrumentDetailPtr ptrIns = pCenter->getInstrument(uKey);
        bool bIsEtf = ptrIns && tkq::isETF(ptrIns->m_stock.m_uSecurityID);

        if (bIsEtf)
        {
            fillTable(IDX_TABLE_ETF_CONTRACTS);
            if (m_pBtnEtfContracts)
            {
                m_pBtnEtfContracts->setText(QStringLiteral("成分股"));
                m_pBtnEtfContracts->setVisible(true);
                m_pBtnEtfContracts->setChecked(true);
            }
            if (m_pBtnContractEtfs)
                m_pBtnContractEtfs->setVisible(false);
            if (m_pStackedLayout)
                m_pStackedLayout->setCurrentIndex(IDX_TABLE_ETF_CONTRACTS);
            // 切换后再刷新列宽, 确保表格可见时尺寸正确
            if (m_pEtfContractsTable)
            {
                m_pEtfContractsTable->adjustColumnWidthOnInit();
                m_pEtfContractsTable->update();
            }
        }
        else
        {
            fillTable(IDX_TABLE_CONTRACT_ETFS);
            if (m_pBtnContractEtfs)
            {
                m_pBtnContractEtfs->setText(QStringLiteral("关联ETF"));
                m_pBtnContractEtfs->setVisible(true);
                m_pBtnContractEtfs->setChecked(true);
            }
            if (m_pBtnEtfContracts)
                m_pBtnEtfContracts->setVisible(false);
            if (m_pStackedLayout)
                m_pStackedLayout->setCurrentIndex(IDX_TABLE_CONTRACT_ETFS);
            // 切换后再刷新列宽, 确保表格可见时尺寸正确
            if (m_pContractEtfsTable)
            {
                m_pContractEtfsTable->adjustColumnWidthOnInit();
                m_pContractEtfsTable->update();
            }
        }
    }

    void CQuoteRelatedListPanel::hideForNonStock()
    {
        // 期货/期权没有关联ETF和成分股, 隐藏整个面板并清空数据
        m_uCurrentKey = 0;

        setVisible(false);  // 隐藏整个面板

        if (m_pBtnEtfContracts)
            m_pBtnEtfContracts->setVisible(false);
        if (m_pBtnContractEtfs)
            m_pBtnContractEtfs->setVisible(false);

        // 清空表格数据
        if (m_pEtfContractsModel)
            m_pEtfContractsModel->clearData();
        if (m_pContractEtfsModel)
            m_pContractEtfsModel->clearData();
    }

    bool CQuoteRelatedListPanel::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        if (nEventID == tkb::EVT_PUSH_BUTTON_CLICKED)
        {
            if (nSenderID == ID_TAB_ETF_CONTRACTS && m_pStackedLayout)
            {
                m_pStackedLayout->setCurrentIndex(IDX_TABLE_ETF_CONTRACTS);
                return true;
            }
            if (nSenderID == ID_TAB_CONTRACT_ETFS && m_pStackedLayout)
            {
                m_pStackedLayout->setCurrentIndex(IDX_TABLE_CONTRACT_ETFS);
                return true;
            }
        }
        // 双击表格行 → 切到对应合约K线
        if (nEventID == tkb::EVT_TABLE_ROW_DOUBLE_CLICKED)
        {
            tkb::CHpfTable* pTable = nullptr;
            if (nSenderID == ID_TABLE_ETF_CONTRACTS)
                pTable = m_pEtfContractsTable;
            else if (nSenderID == ID_TABLE_CONTRACT_ETFS)
                pTable = m_pContractEtfsTable;

            CHpfRelatedTable* pRelTable = pTable ? static_cast<CHpfRelatedTable*>(pTable) : nullptr;
            if (pRelTable && pRelTable->relatedModel())
            {
                tkb::IBaseTableDataQtr qData = pRelTable->relatedModel()->getDataByIndex(static_cast<r_int32>(uIntParam));
                if (qData)
                {
                    r_uint64 uKey = 0;
                    string strMarket;
                    if (nSenderID == ID_TABLE_ETF_CONTRACTS)
                    {
                        CHpfComponentData* pData = static_cast<CHpfComponentData*>(qData.data());
                        if (pData) { uKey = pData->m_uKey; strMarket = pData->m_strMarket; }
                    }
                    else if (nSenderID == ID_TABLE_CONTRACT_ETFS)
                    {
                        CHpfRelEtfData* pData = static_cast<CHpfRelEtfData*>(qData.data());
                        if (pData) { uKey = pData->m_uKey; strMarket = pData->m_strMarket; }
                    }
                    if (uKey != 0)
                        deliverEvent(tkb::EVT_QUOTE_SNAPSHOT_TRUN_DETAIL, -1, uKey,
                            QString::fromStdString(strMarket));
                }
            }
            return true;
        }
        return tkb::IDockableWidget::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    void CQuoteRelatedListPanel::createUi()
    {
        tkb::CWidget* pContainer = new tkb::CWidget("related_list_container", this);
        pContainer->setBackgroundColor(tkb::CLR_Quote_Canvas);

        tkb::CWidgetList* pMainLayout = new tkb::CWidgetList(Qt::Vertical, pContainer);
        pMainLayout->setMargin(0, 0, 0, 0);
        pMainLayout->setSpacing(0);

        // — tab bar —
        tkb::CWidgetList* pTabBar = new tkb::CWidgetList(Qt::Horizontal, pContainer);
        pTabBar->setFixedHeight(RELATED_TAB_BAR_HEIGHT);
        pTabBar->setMargin(0, 0, 0, 0);
        pTabBar->setSpacing(0);
        pTabBar->setBackgroundColor(tkb::CLR_Quote_Strip);

        const QString qsTabStyle = QStringLiteral(
            "QToolButton {"
            "  background: transparent;"
            "  border: none;"
            "  padding: 4px 12px;"
            "  color: %1;"
            "}"
            "QToolButton:checked {"
            "  color: %2;"
            "}"
            "QToolButton:hover {"
            "  color: %3;"
            "}"
        ).arg(TK_COLOR(tkb::CLR_Quote_TabInactive)->name())
         .arg(TK_COLOR(tkb::CLR_Quote_TabActive)->name())
         .arg(TK_COLOR(tkb::CLR_Price_Flat)->name());

        m_pBtnEtfContracts = new CDeliverTabButton(ID_TAB_ETF_CONTRACTS, pTabBar);
        m_pBtnEtfContracts->setText(QStringLiteral("成分股"));
        m_pBtnEtfContracts->setCheckable(true);
        m_pBtnEtfContracts->setAutoExclusive(true);
        m_pBtnEtfContracts->setChecked(true);
        m_pBtnEtfContracts->setStyleSheet(qsTabStyle);
        m_pBtnEtfContracts->resize(m_pBtnEtfContracts->sizeHint());
        pTabBar->addFixedWidget(m_pBtnEtfContracts, tkb::WAC_MIDDLE);

        m_pBtnContractEtfs = new CDeliverTabButton(ID_TAB_CONTRACT_ETFS, pTabBar);
        m_pBtnContractEtfs->setText(QStringLiteral("关联ETF"));
        m_pBtnContractEtfs->setCheckable(true);
        m_pBtnContractEtfs->setAutoExclusive(true);
        m_pBtnContractEtfs->setStyleSheet(qsTabStyle);
        m_pBtnContractEtfs->resize(m_pBtnContractEtfs->sizeHint());
        pTabBar->addFixedWidget(m_pBtnContractEtfs, tkb::WAC_MIDDLE);

        pTabBar->addStretchSpace(1);

        // — stacked content（两个独立表格）—
        tkb::CWidget* pStackHost = new tkb::CWidget("related_stack_host", pContainer);
        pStackHost->setBackgroundColor(tkb::CLR_Quote_Canvas);
        m_pStackedLayout = new tkb::CStackedWidget(pStackHost);

        QSharedPointer<CHpfComponentModel> pCompModel = QSharedPointer<CHpfComponentModel>::create();
        CHpfRelatedTable* pCompTable = new CHpfRelatedTable(ID_TABLE_ETF_CONTRACTS, m_pStackedLayout);
        pCompTable->setRelatedModel(pCompModel);
        m_pEtfContractsModel = pCompModel;
        m_pEtfContractsTable = pCompTable;
        m_pStackedLayout->addWidget(m_pEtfContractsTable);

        QSharedPointer<CHpfRelEtfModel> pEtfModel = QSharedPointer<CHpfRelEtfModel>::create();
        CHpfRelatedTable* pEtfTable = new CHpfRelatedTable(ID_TABLE_CONTRACT_ETFS, m_pStackedLayout);
        pEtfTable->setRelatedModel(pEtfModel);
        m_pContractEtfsModel = pEtfModel;
        m_pContractEtfsTable = pEtfTable;
        m_pStackedLayout->addWidget(m_pContractEtfsTable);

        m_pStackedLayout->setCurrentIndex(IDX_TABLE_ETF_CONTRACTS);

        pStackHost->setInnerStretchWidget(m_pStackedLayout);

        pTabBar->resize(pTabBar->width(), RELATED_TAB_BAR_HEIGHT);
        pMainLayout->addFixedWidget(pTabBar, tkb::WAC_FILL);
        pMainLayout->addStretchWidget(pStackHost, 1, tkb::WAC_FILL);

        pContainer->setInnerStretchWidget(pMainLayout);

        setWidget(pContainer, tkb::IDockableWidget::Insert_NoScroll);
    }

    void CQuoteRelatedListPanel::fillTable(r_int32 nTableIndex)
    {
        tkb::CHpfTable* pTable = (nTableIndex == IDX_TABLE_ETF_CONTRACTS) ? m_pEtfContractsTable : m_pContractEtfsTable;
        if (!pTable)
            return;

        CHpfRelatedTable* pRelTable = static_cast<CHpfRelatedTable*>(pTable);

        QSharedPointer<tkb::CHpfTableModel> pModel = (nTableIndex == IDX_TABLE_ETF_CONTRACTS) ? m_pEtfContractsModel : m_pContractEtfsModel;
        if (!pModel)
        {
            if (nTableIndex == IDX_TABLE_ETF_CONTRACTS)
                pModel = QSharedPointer<CHpfComponentModel>::create();
            else
                pModel = QSharedPointer<CHpfRelEtfModel>::create();
            pRelTable->setRelatedModel(pModel);
            if (nTableIndex == IDX_TABLE_ETF_CONTRACTS)
                m_pEtfContractsModel = pModel;
            else
                m_pContractEtfsModel = pModel;
        }
        pModel->clearData();

        tkd::CInstrumentCenter* pCenter = tkd::CInstrumentCenter::instance();
        if (!pCenter)
        {
            pRelTable->adjustColumnWidthOnInit();
            pRelTable->update();
            return;
        }

        QList<tkb::IBaseTableDataQtr> dataList;
        r_int32 nCount = 0;

        if (nTableIndex == IDX_TABLE_ETF_CONTRACTS && m_uCurrentKey != 0)
        {
            // ── 成分股: 显示当前 ETF 的成分股列表 ──
            // m_uCurrentKey 是 stockHash, 但 ETF 成分股存储用 CETFDetail::genHashKey, 需转换
            r_uint64 uETFKey = m_uCurrentKey;
            tks::CStockInstrumentDetailPtr ptrEtfIns = pCenter->getInstrument(m_uCurrentKey);
            if (ptrEtfIns)
                uETFKey = tks::CETFDetail::genHashKey(ptrEtfIns->m_stock.m_strExchangeID, ptrEtfIns->m_stock.m_strInstrumentID);

            // 获取 ETF 每CU净值, 用于计算成分股占ETF比重
            tks::CETFDetailPtr ptrETFDetail = pCenter->getETFDetail(uETFKey);
            double dETFFundNav = 0;
            if (ptrETFDetail) dETFFundNav = ptrETFDetail->m_navPerCU; // 每CU净值

            vector<tkd::CInstrumentCenter::SETFComponentStock> components = pCenter->getETFComponents(uETFKey);
            for (const tkd::CInstrumentCenter::SETFComponentStock& cs : components)
            {
                r_uint64 uCompKey = tkq::stockHash(cs.strMarket, cs.strCode);
                tks::CStockInstrumentDetailPtr ptrIns = pCenter->getInstrument(uCompKey);
                tks::CStockInstrumentPricePtr ptrPrice = tkd::CQuotePriceCenter::instance()->getPrice(uCompKey);

                QSharedPointer<CHpfComponentData> qData = QSharedPointer<CHpfComponentData>::create();
                if (ptrIns)
                {
                    qData->m_qsCode = tkb::sToQs(ptrIns->m_stock.m_strInstrumentID);
                    qData->m_qsName = tkb::sToQs(ptrIns->m_stock.m_strInstrumentName);
                    qData->m_nPriceDecimals = priceDecimals(ptrIns->m_stock.m_uSecurityID);
                }
                else
                {
                    qData->m_qsCode = tkb::sToQs(cs.strCode);
                    qData->m_qsName = tkb::sToQs(cs.strName);
                }
                qData->m_uKey = uCompKey;
                qData->m_strMarket = cs.strMarket;
                if (ptrPrice)
                {
                    qData->m_dLastPrice = ptrPrice->m_dLastPrice;
                    qData->m_dUpDownRate = ptrPrice->m_dUpDownRate;
                }
                qData->m_nVolume = cs.nVolume;
                qData->m_nCashSubFlag = cs.nCashSubFlag;
                // 占ETF比重 = (成分股数量 × 成分股最新价) / (ETF每CU净值) × 100
                if (dETFFundNav > 0 && ptrPrice && ptrPrice->m_dLastPrice > 0)
                    qData->m_dWeight = (cs.nVolume * ptrPrice->m_dLastPrice) / dETFFundNav * 100.0;
                qData->m_nAddSeq = nCount;
                dataList.append(qData);
                ++nCount;
            }
        }
        else if (nTableIndex == IDX_TABLE_CONTRACT_ETFS && m_uCurrentKey != 0)
        {
            // ── 关联ETF: 显示包含当前股票的 ETF 列表 ──
            // 当前股票价格只查一次, 避免在内层循环中重复查询
            tks::CStockInstrumentPricePtr ptrStockPrice = tkd::CQuotePriceCenter::instance()->getPrice(m_uCurrentKey);

            vector<r_uint64> etfKeys = pCenter->getETFsByStock(m_uCurrentKey);
            for (r_uint64 uETFKey : etfKeys)
            {
                tks::CETFDetailPtr ptrETF = pCenter->getETFDetail(uETFKey);
                if (!ptrETF)
                    continue;

                r_uint64 uStockKey = tkq::stockHash(ptrETF->m_etfExchID, ptrETF->m_etfCode);
                tks::CStockInstrumentDetailPtr ptrIns = pCenter->getInstrument(uStockKey);
                tks::CStockInstrumentPricePtr ptrPrice = tkd::CQuotePriceCenter::instance()->getPrice(uStockKey);

                QSharedPointer<CHpfRelEtfData> qData = QSharedPointer<CHpfRelEtfData>::create();
                if (ptrIns)
                {
                    qData->m_qsCode = tkb::sToQs(ptrIns->m_stock.m_strInstrumentID);
                    qData->m_qsName = tkb::sToQs(ptrIns->m_stock.m_strInstrumentName);
                    qData->m_nPriceDecimals = priceDecimals(ptrIns->m_stock.m_uSecurityID);
                }
                else
                {
                    qData->m_qsCode = tkb::sToQs(ptrETF->m_etfCode);
                    qData->m_qsName = tkb::sToQs(ptrETF->m_etfName);
                }
                qData->m_uKey = uStockKey;
                qData->m_strMarket = ptrETF->m_etfExchID;
                if (ptrPrice)
                {
                    qData->m_dLastPrice = ptrPrice->m_dLastPrice;
                    qData->m_dUpDownRate = ptrPrice->m_dUpDownRate;
                }
                // 单位净值 (每份净值)
                qData->m_dNavPerCU = ptrETF->m_nav;

                // 基金规模 = 总份额 × 最新价 (元, formatLargeNumber 自动转万/亿)
                // m_dTotalVolume 单位为手, 需乘以 lotMultiplier(ETF=100) 转为份
                if (ptrIns && ptrPrice && ptrPrice->m_dLastPrice > 0)
                    qData->m_dFundScale = ptrIns->m_dTotalVolume
                        * tkq::lotMultiplier(ptrIns->m_stock.m_uSecurityID)
                        * ptrPrice->m_dLastPrice;

                // 从ETF成分股中查找当前股票的持仓数量
                vector<tkd::CInstrumentCenter::SETFComponentStock> components =
                    pCenter->getETFComponents(uETFKey);
                for (const tkd::CInstrumentCenter::SETFComponentStock& cs : components)
                {
                    r_uint64 csKey = tkq::stockHash(cs.strMarket, cs.strCode);
                    if (csKey == m_uCurrentKey)
                    {
                        qData->m_nVolume = cs.nVolume;
                        // 占比 = 持仓数量 × 股票最新价 / ETF每CU净值 × 100
                        double dETFFundNav = ptrETF->m_navPerCU;
                        if (dETFFundNav > 0 && ptrStockPrice && ptrStockPrice->m_dLastPrice > 0)
                            qData->m_dWeight = (cs.nVolume * ptrStockPrice->m_dLastPrice) / dETFFundNav * 100.0;
                        break;
                    }
                }
                qData->m_nAddSeq = nCount;
                dataList.append(qData);
                ++nCount;
            }
        }

        // 批量替换: O(n log n) 排序, 替代逐个 updateData 的 O(n²)
        pModel->reloadData(dataList);
        pRelTable->adjustColumnWidthOnInit();
        pRelTable->update();
    }

}
