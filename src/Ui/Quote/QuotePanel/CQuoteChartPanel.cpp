#include "CQuoteChartPanel.h"
#include "CQuoteCompactListPanel.h"
#include "CQuoteStockListPanel.h"
#include "CQuoteRelatedListPanel.h"
#include "CQuoteOrderBookPanel.h"
#include <QWidget/BaseWidget/CWidget.h>
#include <QWidget/BaseWidget/CWidgetList.h>
#include <QWidget/DockWidget/CDockSplitter.h>
#include <QWidget/CustomWidget/CFilterTabBar.h>
#include <QWidget/KLineWidget/CKLineMainWidget.h>
#include <DataCenter/CInstrumentCenter.h>
#include <DataCenter/CWatchlistManager.h>
#include <Quote/tks_QuoteStructs.h>
#include <UiResource/CThemeManager.h>
#include <UiResource/CThemeDef.h>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QFrame>
#include <QtWidgets/QMenu>
#include <QtGui/QAction>

namespace tkc
{
    /************************************************************************/
    /* class CQuoteChartPanel                                              */
    /************************************************************************/
    CQuoteChartPanel::CQuoteChartPanel(QWidget* parent /*= nullptr*/)
        : tkb::IDockableWidget("K线详情", parent)
        , m_bDetailPageCreated(false)
        , m_pDetailHolder(nullptr)
        , m_pKLineWidget(nullptr)
        , m_pCompactListPanel(nullptr)
        , m_pRelatedListPanel(nullptr)
        , m_pOrderBookPanel(nullptr)
        , m_uPrevTimeShareKey(0)
        , m_pCompactListBar(nullptr)
        , m_pCompactMktBtn(nullptr)
        , m_nCompactTabCount(0)
        , m_pContainer(nullptr)
    {
        setBackgroundColor(tkb::CLR_WIDGET_Quote);
        createUi();
    }

    CQuoteChartPanel::~CQuoteChartPanel()
    {
    }

    void CQuoteChartPanel::enterChartMode(r_uint64 uKey)
    {
        ensureDetailPage();   // 延迟创建详情页（首次进入时才创建）

        // 查询合约详情，设置给各面板
        tkd::CInstrumentCenter* pCenter = tkd::CInstrumentCenter::instance();
        if (!pCenter) return;
        tks::CStockInstrumentDetailPtr ptrIns = pCenter->getInstrument(uKey);

        if (ptrIns && m_pKLineWidget)
        {
            m_pKLineWidget->setInstrument(ptrIns);

            // 退订上一个合约的分时 (setInstrument 内部已订阅新合约, 此处仅退订旧合约)
            if (m_uPrevTimeShareKey != 0 && m_uPrevTimeShareKey != uKey)
                pCenter->subscribeTimeShare(m_uPrevTimeShareKey, false);
            m_uPrevTimeShareKey = uKey;
        }

        if (m_pOrderBookPanel)
            m_pOrderBookPanel->setStock(uKey);
        if (m_pRelatedListPanel)
            m_pRelatedListPanel->setStock(uKey);

        // 根据合约类型设置简表市场下拉: 股票→0, 期货→1, 期权→2
        if (ptrIns && m_pCompactMktBtn)
        {
            tkq::TKSecuClass secID = ptrIns->m_stock.m_uSecurityID;
            r_int32 nMarketIndex = 0; // 默认股票
            if (tkq::isOption(secID))
                nMarketIndex = 2;
            else if (tkq::isFuture(secID))
                nMarketIndex = 1;
            setCompactMarketIndex(nMarketIndex);
        }
    }

    void CQuoteChartPanel::exitChartMode()
    {
        // 简表保留状态，K线/盘口/关联合约由 CQuotePanelManager 切换页面
    }

    bool CQuoteChartPanel::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        // 加入/移除自选
        if (nEventID == tkb::EVT_QUOTE_FAVORITE_TOGGLE)
        {
            r_uint64 uKey = uIntParam;
            bool bAdd = (qsParam == QStringLiteral("1"));
            if (bAdd)
                tkd::CWatchlistManager::instance()->addStock(uKey);
            else
                tkd::CWatchlistManager::instance()->removeStock(uKey);
            return true;
        }

        // 简表分类标签点击
        if (nEventID == tkb::EVT_PUSH_BUTTON_CLICKED)
        {
            if (nSenderID >= ID_COMPACT_SH_A && nSenderID <= ID_COMPACT_BOND)
            {
                applyCompactTabFilter((nSenderID - ID_COMPACT_SH_A) / 100);
                return true;
            }
            // 期货市场标签
            if (nSenderID >= ID_COMPACT_FUTURE_CFFEX && nSenderID <= ID_COMPACT_FUTURE_GFEX && (nSenderID % 100 == 0))
            {
                static const char* s_exchanges[] = { "IF", "SF", "DF", "ZF", "INE", "GF" };
                r_int32 nIdx = (nSenderID - ID_COMPACT_FUTURE_CFFEX) / 100;
                m_strCompactExchange = QString::fromLatin1(s_exchanges[nIdx]);
                static const r_int32 s_vLayers[] = { 200100, 200200, 200300, 200400, 200500, 200600 };
                for (r_int32 i = 0; i < 6; ++i)
                    m_pCompactListBar->setLayerVisible(s_vLayers[i], i == nIdx);
                m_pCompactListBar->selectTab(0);
                if (m_pCompactListPanel)
                    m_pCompactListPanel->setFutureMarketFilter(m_strCompactExchange);
                return true;
            }
            // 品种标签
            if (nSenderID == ID_COMPACT_VARIETY_ALL)
            {
                if (m_pCompactListPanel)
                    m_pCompactListPanel->setFutureMarketFilter(m_strCompactExchange);
                return true;
            }
            if (nSenderID > ID_COMPACT_VARIETY_ALL)
            {
                QMap<r_int32, QPair<QString,r_int32> >::iterator it = m_compactVarietyTabMap.find(nSenderID);
                if (it != m_compactVarietyTabMap.end() && m_pCompactListPanel)
                    m_pCompactListPanel->setFutureMarketFilter(it.value().first, it.value().second);
                return true;
            }
        }

        return tkb::IDockableWidget::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    void CQuoteChartPanel::createUi()
    {
        // 容器: 详情页内容(fills) + 简表菜单栏(fixed)
        tkb::CWidgetList* pContainer = new tkb::CWidgetList(Qt::Vertical);
        pContainer->setMargin(0, 0, 0, 0);
        pContainer->setSpacing(1);
        pContainer->setBackgroundColor(tkb::CLR_Quote_MenuSep);

        // 详情页占位 widget（延迟创建，首次 enterChartMode 时才 build）
        m_pDetailHolder = new tkb::CWidget("chart_detail_holder");
        m_pDetailHolder->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        pContainer->addStretchWidget(m_pDetailHolder, 1, tkb::WAC_FILL);

        // 底部菜单栏 (双排在一个 CFilterTabBar 内)
        m_pCompactListBar = createCompactListBar();
        pContainer->addFixedWidget(m_pCompactListBar, tkb::WAC_FILL);
        m_pContainer = pContainer;

        setWidget(pContainer, tkb::IDockableWidget::Insert_NoScroll);
    }

    void CQuoteChartPanel::ensureDetailPage()
    {
        if (m_bDetailPageCreated)
            return;

        m_bDetailPageCreated = true;

        // 在占位 widget 上构建详情页
        if (!m_pDetailHolder) return;

        tkb::CDockSplitter* pHSplitter = new tkb::CDockSplitter(Qt::Horizontal, m_pDetailHolder);
        pHSplitter->setChildrenCollapsible(false);
        pHSplitter->setHandleWidth(2);
        pHSplitter->setStyleSheet("QSplitter::handle { background: #283448; } QSplitter::handle:hover { background: #3B82F6; }");

        // 左侧 — 精简合约列表
        m_pCompactListPanel = new CQuoteCompactListPanel(pHSplitter);
        pHSplitter->addWidget(m_pCompactListPanel);

        // 中间 — 垂直分割：K线(上) + 关联合约(下)
        tkb::CDockSplitter* pVSplitter = new tkb::CDockSplitter(Qt::Vertical, pHSplitter);
        pVSplitter->setChildrenCollapsible(false);
        pVSplitter->setHandleWidth(2);
        pVSplitter->setStyleSheet("QSplitter::handle { background: #283448; } QSplitter::handle:hover { background: #3B82F6; }");
        m_pKLineWidget = new tkb::CKLineMainWidget(pVSplitter);
        pVSplitter->addWidget(m_pKLineWidget);
        m_pRelatedListPanel = new CQuoteRelatedListPanel(pVSplitter);
        pVSplitter->addWidget(m_pRelatedListPanel);
        pHSplitter->addWidget(pVSplitter);

        // 右侧 — 五档盘口
        m_pOrderBookPanel = new CQuoteOrderBookPanel(pHSplitter);
        pHSplitter->addWidget(m_pOrderBookPanel);

        // 初始尺寸：左精简列表350 | 右盘口300 | 中间K线取剩余全部
        pHSplitter->setSizes({ 355, 630, 300 });
        pHSplitter->setStretchFactor(0, 0);
        pHSplitter->setStretchFactor(1, 1);
        pHSplitter->setStretchFactor(2, 0);
        pVSplitter->setSizes({ 500, 172 });

        m_pDetailHolder->setInnerStretchWidget(pHSplitter);

        // 填充精简合约列表（只需一次）
        if (m_pCompactListPanel)
            m_pCompactListPanel->populateStockList();
    }

    // 品种定义 (按交易所)
    struct CompactVarDef { const char* code; const char* name; };
    static const CompactVarDef s_cVar[] = {
        {"IF","沪深300"},{"IH","上证50"},{"IC","中证500"},{"IM","中证1000"},
        {"T","十年国债"},{"TF","五年国债"},{"TS","二年国债"}};
    static const CompactVarDef s_sVar[] = {
        {"CU","铜"},{"AL","铝"},{"ZN","锌"},{"PB","铅"},{"NI","镍"},{"SN","锡"},
        {"AU","黄金"},{"AG","白银"},{"RB","螺纹钢"},{"HC","热轧卷板"},{"SS","不锈钢"},
        {"FU","燃料油"},{"BU","沥青"},{"RU","橡胶"},{"SP","纸浆"}};
    static const CompactVarDef s_dVar[] = {
        {"A","豆一"},{"M","豆粕"},{"Y","豆油"},{"P","棕榈油"},{"C","玉米"},{"CS","玉米淀粉"},
        {"JD","鸡蛋"},{"L","塑料"},{"V","PVC"},{"PP","聚丙烯"},{"J","焦炭"},{"JM","焦煤"},
        {"I","铁矿石"},{"EG","乙二醇"},{"EB","苯乙烯"},{"PG","液化气"}};
    static const CompactVarDef s_zVar[] = {
        {"SR","白糖"},{"CF","棉花"},{"TA","PTA"},{"MA","甲醇"},{"OI","菜油"},{"RM","菜粕"},
        {"SF","硅铁"},{"SM","锰硅"},{"FG","玻璃"},{"AP","苹果"},{"CJ","红枣"},{"UR","尿素"},
        {"SA","纯碱"},{"PF","短纤"},{"SH","烧碱"}};
    static const CompactVarDef s_iVar[] = {
        {"SC","原油"},{"LU","低硫燃油"},{"BC","国际铜"},{"NR","20号胶"},{"EU","欧线集运"}};
    static const CompactVarDef s_gVar[] = {
        {"SI","工业硅"},{"LC","碳酸锂"}};

    tkb::CFilterTabBar* CQuoteChartPanel::createCompactListBar()
    {
        tkb::CFilterTabBar* pBar = new tkb::CFilterTabBar();
        pBar->setBackgroundColor(tkb::CLR_WIDGET_Quote);
        pBar->setFixedHeight(36);

        // ── 第一行: 品种行 (仅期货模式可见) ──
        pBar->addTab(ID_COMPACT_VARIETY_ALL, QStringLiteral("全部"), true);

        struct VarSet { const CompactVarDef* items; r_int32 count; const char* exchange; };
        static const VarSet s_varSets[] = {
            { s_cVar, (r_int32)(sizeof(s_cVar)/sizeof(s_cVar[0])),    "IF"  },
            { s_sVar, (r_int32)(sizeof(s_sVar)/sizeof(s_sVar[0])),    "SF"  },
            { s_dVar, (r_int32)(sizeof(s_dVar)/sizeof(s_dVar[0])),    "DF"  },
            { s_zVar, (r_int32)(sizeof(s_zVar)/sizeof(s_zVar[0])),    "ZF"  },
            { s_iVar, (r_int32)(sizeof(s_iVar)/sizeof(s_iVar[0])),    "INE" },
            { s_gVar, (r_int32)(sizeof(s_gVar)/sizeof(s_gVar[0])),    "GF"  },
        };
        static const r_int32 s_varietyLayers[] = { 200100, 200200, 200300, 200400, 200500, 200600 };
        for (r_int32 i = 0; i < 6; ++i)
        {
            r_int32 nLayerBase = s_varietyLayers[i];
            for (r_int32 j = 0; j < s_varSets[i].count; ++j)
            {
                r_int32 nTabID = nLayerBase + 1 + j;
                QString qsLabel = QString::fromLatin1(s_varSets[i].items[j].code) +
                    QStringLiteral(" ") + QString::fromUtf8(s_varSets[i].items[j].name);
                pBar->addTab(nTabID, qsLabel, true);
                m_compactVarietyTabMap[nTabID] = qMakePair(QString::fromLatin1(s_varSets[i].exchange), j);
            }
            pBar->setLayerVisible(nLayerBase, false);
        }
        pBar->setRowVisible(0, false);

        // ── 第二行: 市场行 ──
        pBar->newRow();

        QToolButton* pMktBtn = pBar->addSingleDropdown(QStringLiteral("市场"),
            { QStringLiteral("股票"), QStringLiteral("期货"), QStringLiteral("期权") }, 0, 0,
            ":/btn_quote/image/svg/button/Quote/tk_img_tab_market.svg");
        m_pCompactMktBtn = pMktBtn;

        QMenu* pMktMenu = pMktBtn->menu();
        if (pMktMenu)
        {
            QObject::connect(pMktMenu, &QMenu::triggered, this, [this, pMktMenu](QAction* act) {
                r_int32 nIndex = pMktMenu->actions().indexOf(act);
                if (nIndex >= 0)
                    onCompactMarketChanged(nIndex);
            });
        }

        // 股票层控件
        pBar->addSeparator(100000);
        pBar->addTab(ID_COMPACT_SH_A, QStringLiteral("沪A"), false,
            ":/btn_quote/image/svg/button/Quote/tk_img_tab_stock.svg");
        pBar->addTab(ID_COMPACT_SZ_A, QStringLiteral("深A"), false,
            ":/btn_quote/image/svg/button/Quote/tk_img_tab_stock_sz.svg");
        pBar->addTab(ID_COMPACT_CHUANGYE, QStringLiteral("创业板"), false,
            ":/btn_quote/image/svg/button/Quote/tk_img_tab_growth.svg");
        pBar->addTab(ID_COMPACT_KECHUANG, QStringLiteral("科创板"), false,
            ":/btn_quote/image/svg/button/Quote/tk_img_tab_star.svg");
        pBar->addTab(ID_COMPACT_ETF, QStringLiteral("ETF"), false,
            ":/btn_quote/image/svg/button/Quote/tk_img_tab_etf.svg");
        pBar->addTab(ID_COMPACT_BOND, QStringLiteral("可转债"), false,
            ":/btn_quote/image/svg/button/Quote/tk_img_tab_bond.svg");
        pBar->selectTab(0);

        // 期货层控件
        struct FutureMarketDef { r_int32 id; const char* name; };
        static const FutureMarketDef s_futureMarkets[] = {
            { ID_COMPACT_FUTURE_CFFEX, "中金所" },
            { ID_COMPACT_FUTURE_SHFE,  "上期所" },
            { ID_COMPACT_FUTURE_DCE,   "大商所" },
            { ID_COMPACT_FUTURE_CZCE,  "郑商所" },
            { ID_COMPACT_FUTURE_INE,   "能源中心" },
            { ID_COMPACT_FUTURE_GFEX,  "广期所" },
        };
        for (const FutureMarketDef& fm : s_futureMarkets)
            pBar->addTab(fm.id, QString::fromUtf8(fm.name));
        pBar->setLayerVisible(200000, false);

        // 分类标签过滤值
        tkq::TKSecuClass (*makeFilter)(r_uint64, r_uint64, r_uint64) = [](r_uint64 major, r_uint64 market, r_uint64 board) {
            tkq::SecurityType t;
            t.setMajorKind(major);
            if (market) t.setMarket(market);
            if (board)  t.setBoard(board);
            return t.value();
        };
        using ST = tkq::SecurityType;
        m_compactTabFilters[0] = makeFilter(ST::MAJOR_KIND_STOCK, ST::MARKET_SH, ST::BOARD_ZHU_BAN_A);
        m_compactTabFilters[1] = makeFilter(ST::MAJOR_KIND_STOCK, ST::MARKET_SZ, ST::BOARD_ZHONG_XIAO_BAN);
        m_compactTabFilters[2] = makeFilter(ST::MAJOR_KIND_STOCK, ST::MARKET_SZ, ST::BOARD_CHUANG_YE_BAN);
        m_compactTabFilters[3] = makeFilter(ST::MAJOR_KIND_STOCK, ST::MARKET_SH, ST::BOARD_KE_CHUANG_BAN);
        m_compactTabFilters[4] = makeFilter(ST::MAJOR_KIND_FUND, 0, 0);
        m_compactTabFilters[5] = makeFilter(ST::MAJOR_KIND_BOND, 0, 0);
        m_nCompactTabCount = 6;

        return pBar;
    }

    void CQuoteChartPanel::applyCompactTabFilter(r_int32 nTabIndex)
    {
        if (nTabIndex < 0 || nTabIndex >= m_nCompactTabCount)
            return;
        if (m_pCompactListPanel)
            m_pCompactListPanel->setCompactCategoryFilter(m_compactTabFilters[nTabIndex]);
    }

    void CQuoteChartPanel::onCompactMarketChanged(r_int32 nIndex)
    {
        // nIndex: 0=股票 1=期货 2=期权 (EMarketDropdown)
        m_pCompactListBar->setLayerVisible(100000, nIndex == MARKET_DROPDOWN_STOCK);
        m_pCompactListBar->setLayerVisible(200000, nIndex == MARKET_DROPDOWN_FUTURE);

        // 品种行: show/hide 整行
        bool bShowVariety = (nIndex == MARKET_DROPDOWN_FUTURE);
        m_pCompactListBar->setRowVisible(0, bShowVariety);
        static const r_int32 s_vLayers[] = { 200100, 200200, 200300, 200400, 200500, 200600 };
        for (r_int32 layer : s_vLayers)
            m_pCompactListBar->setLayerVisible(layer, false);

        // 高度: 期货模式双排
        r_int32 nBarHeight = bShowVariety ? 60 : 36;
        m_pCompactListBar->setFixedHeight(nBarHeight);
        m_pCompactListBar->resize(m_pCompactListBar->width(), nBarHeight);
        if (m_pContainer)
            m_pContainer->updateWidgetLength(m_pCompactListBar);

        if (m_pCompactListPanel)
            m_pCompactListPanel->setLocalMarketType(nIndex);

        if (nIndex == MARKET_DROPDOWN_FUTURE)
        {
            static const r_int32 s_compactTabIDs[] = {
                ID_COMPACT_FUTURE_CFFEX, ID_COMPACT_FUTURE_SHFE, ID_COMPACT_FUTURE_DCE,
                ID_COMPACT_FUTURE_CZCE, ID_COMPACT_FUTURE_INE, ID_COMPACT_FUTURE_GFEX
            };
            r_int32 nBtnIdx = m_pCompactListBar->findTabIndex(s_compactTabIDs[0]);
            if (nBtnIdx >= 0)
                m_pCompactListBar->selectTab(nBtnIdx);

            m_strCompactExchange = QStringLiteral("IF");
            m_pCompactListBar->setLayerVisible(200100, true);
            m_pCompactListBar->selectTab(0);
            if (m_pCompactListPanel)
                m_pCompactListPanel->setFutureMarketFilter(QStringLiteral("IF"));
        }
    }

    void CQuoteChartPanel::setCompactMarketIndex(r_int32 nIndex)
    {
        if (!m_pCompactMktBtn)
            return;

        // 更新菜单勾选状态
        QMenu* pMenu = m_pCompactMktBtn->menu();
        if (pMenu)
        {
            const QList<QAction*>& acts = pMenu->actions();
            for (r_int32 i = 0; i < acts.size(); ++i)
                acts[i]->setChecked(i == nIndex);
            if (nIndex >= 0 && nIndex < acts.size())
                m_pCompactMktBtn->setText(acts[nIndex]->text());
        }

        onCompactMarketChanged(nIndex);
    }

}
