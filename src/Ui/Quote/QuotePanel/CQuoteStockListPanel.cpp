#include "CQuoteStockListPanel.h"
#include "CQuoteSnapshotWidget.h"
#include <QWidget/BaseWidget/CWidget.h>
#include <QWidget/BaseWidget/CWidgetList.h>
#include <QWidget/CustomWidget/CFilterTabBar.h>
#include <UiResource/CThemeManager.h>
#include <UiResource/CThemeDef.h>
#include <quoter/SecurityCategory.h>
#include <quoter/QuoteMeta.h>
#include <Env/CUserSettings.h>
#include <DataCenter/CWatchlistManager.h>
#include <Quote/tks_QuoteStructs.h>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QFrame>
#include <QtWidgets/QMenu>
#include <QtGui/QAction>

namespace tkc
{
    /************************************************************************/
    /* class CQuoteStockListPanel                                          */
    /************************************************************************/

    CQuoteStockListPanel::CQuoteStockListPanel(QWidget* parent /*= nullptr*/)
        : tkb::IDockableWidget("报价列表", parent)
        , m_pSnapshotWidget(nullptr)
        , m_pCategoryBar(nullptr)
        , m_pMktBtn(nullptr)
        , m_nSingleTabCount(0)
        , m_pContainer(nullptr)
    {
        setBackgroundColor(tkb::CLR_WIDGET_Quote);
        createUi();
    }

    CQuoteStockListPanel::~CQuoteStockListPanel()
    {
    }

    void CQuoteStockListPanel::setCategoryFilter(tkq::TKSecuClass id)
    {
        if (m_pSnapshotWidget)
            m_pSnapshotWidget->setCategoryFilter(id);
    }

    void CQuoteStockListPanel::setWatchlistMode(bool bWatchlist)
    {
        if (m_pSnapshotWidget)
            m_pSnapshotWidget->setWatchlistMode(bWatchlist);
    }

    bool CQuoteStockListPanel::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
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

        if (nEventID == tkb::EVT_PUSH_BUTTON_CLICKED)
        {
            // 自选股标签
            if (nSenderID == ID_TAB_WATCHLIST)
            {
                setWatchlistMode(true);
                return true;
            }
            // 分类标签 (上海A/深圳A/创业板/科创板/可转债/指数)
            if (nSenderID >= ID_TAB_SH_A && nSenderID <= ID_TAB_INDEX)
            {
                applySingleTabFilter((nSenderID - ID_TAB_SH_A) / 100);
                return true;
            }
            // 期货市场标签 (中金所/上期所/大商所/郑商所/能源中心/广期所)
            if (nSenderID >= ID_TAB_FUTURE_CFFEX && nSenderID <= ID_TAB_FUTURE_GFEX && (nSenderID % 100 == 0))
            {
                applyFutureMarketFilter((nSenderID - ID_TAB_FUTURE_CFFEX) / 100);
                return true;
            }
            // 品种标签 (品种行): "全部" 或具体品种
            if (nSenderID == ID_VARIETY_ALL)
            {
                if (m_pSnapshotWidget)
                    m_pSnapshotWidget->setFutureMarket(m_strCurrentExchange);
                return true;
            }
            if (nSenderID > ID_VARIETY_ALL)
            {
                QMap<r_int32, QPair<QString,r_int32> >::iterator it = m_varietyTabMap.find(nSenderID);
                if (it != m_varietyTabMap.end() && m_pSnapshotWidget)
                    m_pSnapshotWidget->setFutureMarket(it.value().first, it.value().second);
                return true;
            }
        }

        return tkb::IDockableWidget::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    void CQuoteStockListPanel::createUi()
    {
        m_pSnapshotWidget = new CQuoteSnapshotWidget();
        m_pCategoryBar = createCategoryBar();

        tkb::CWidgetList* pContainer = new tkb::CWidgetList(Qt::Vertical);
        pContainer->setMargin(0, 0, 0, 0);
        pContainer->setSpacing(1);
        pContainer->setBackgroundColor(tkb::CLR_Quote_MenuSep);
        pContainer->addStretchWidget(m_pSnapshotWidget, 1, tkb::WAC_FILL);
        pContainer->addFixedWidget(m_pCategoryBar, tkb::WAC_FILL);
        m_pContainer = pContainer;

        setWidget(pContainer, tkb::IDockableWidget::Insert_NoScroll);

        // 根据用户订阅的市场设置默认市场: 股票→0, 期货→1, 期权→2
        std::vector<tksc::MarketSelectionItem> markets = tksc::CUserSettings::instance()->getMarketSelection();
        bool bHasStock = false, bHasFuture = false, bHasOption = false;
        for (const tksc::MarketSelectionItem& m : markets)
        {
            if (!m.bSelected) continue;
            if (isStockMarket(m.strMarket))
                bHasStock = true;
            else if (isOptionMarket(m.strMarket))
                bHasOption = true;
            else if (isFutureMarket(m.strMarket))
                bHasFuture = true;
        }
        EMarketDropdown eDefault = MARKET_DROPDOWN_STOCK;
        if (!bHasStock && bHasFuture)
            eDefault = MARKET_DROPDOWN_FUTURE;
        else if (!bHasStock && !bHasFuture && bHasOption)
            eDefault = MARKET_DROPDOWN_OPTION;
        setMarketDropdownIndex(eDefault);
    }

    // 品种定义 (按交易所)
    struct VarietyDef { const char* code; const char* name; };
    static const VarietyDef s_cffexVar[] = {
        {"IF","沪深300"},{"IH","上证50"},{"IC","中证500"},{"IM","中证1000"},
        {"T","十年国债"},{"TF","五年国债"},{"TS","二年国债"}};
    static const VarietyDef s_shfeVar[] = {
        {"CU","铜"},{"AL","铝"},{"ZN","锌"},{"PB","铅"},{"NI","镍"},{"SN","锡"},
        {"AU","黄金"},{"AG","白银"},{"RB","螺纹钢"},{"HC","热轧卷板"},{"SS","不锈钢"},
        {"FU","燃料油"},{"BU","沥青"},{"RU","橡胶"},{"SP","纸浆"}};
    static const VarietyDef s_dceVar[] = {
        {"A","豆一"},{"M","豆粕"},{"Y","豆油"},{"P","棕榈油"},{"C","玉米"},{"CS","玉米淀粉"},
        {"JD","鸡蛋"},{"L","塑料"},{"V","PVC"},{"PP","聚丙烯"},{"J","焦炭"},{"JM","焦煤"},
        {"I","铁矿石"},{"EG","乙二醇"},{"EB","苯乙烯"},{"PG","液化气"}};
    static const VarietyDef s_czceVar[] = {
        {"SR","白糖"},{"CF","棉花"},{"TA","PTA"},{"MA","甲醇"},{"OI","菜油"},{"RM","菜粕"},
        {"SF","硅铁"},{"SM","锰硅"},{"FG","玻璃"},{"AP","苹果"},{"CJ","红枣"},{"UR","尿素"},
        {"SA","纯碱"},{"PF","短纤"},{"SH","烧碱"}};
    static const VarietyDef s_ineVar[] = {
        {"SC","原油"},{"LU","低硫燃油"},{"BC","国际铜"},{"NR","20号胶"},{"EU","欧线集运"}};
    static const VarietyDef s_gfexVar[] = {
        {"SI","工业硅"},{"LC","碳酸锂"}};

    tkb::CFilterTabBar* CQuoteStockListPanel::createCategoryBar()
    {
        tkb::CFilterTabBar* pBar = new tkb::CFilterTabBar();
        pBar->setBackgroundColor(tkb::CLR_WIDGET_Quote);
        pBar->setFixedHeight(36);

        // ── 第一行: 品种行 (仅期货模式可见) ──
        pBar->addTab(ID_VARIETY_ALL, QStringLiteral("全部"), true);

        struct VarSet { const VarietyDef* items; r_int32 count; const char* exchange; };
        static const VarSet s_varSets[] = {
            { s_cffexVar, (r_int32)(sizeof(s_cffexVar)/sizeof(s_cffexVar[0])),    "IF"  },
            { s_shfeVar,  (r_int32)(sizeof(s_shfeVar)/sizeof(s_shfeVar[0])),      "SF"  },
            { s_dceVar,   (r_int32)(sizeof(s_dceVar)/sizeof(s_dceVar[0])),        "DF"  },
            { s_czceVar,  (r_int32)(sizeof(s_czceVar)/sizeof(s_czceVar[0])),      "ZF"  },
            { s_ineVar,   (r_int32)(sizeof(s_ineVar)/sizeof(s_ineVar[0])),        "INE" },
            { s_gfexVar,  (r_int32)(sizeof(s_gfexVar)/sizeof(s_gfexVar[0])),      "GF"  },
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
                m_varietyTabMap[nTabID] = qMakePair(QString::fromLatin1(s_varSets[i].exchange), j);
            }
            pBar->setLayerVisible(nLayerBase, false);
        }
        pBar->setRowVisible(0, false);

        // ── 第二行: 市场行 ──
        pBar->newRow();

        // 市场类型单选下拉 — 始终可见, 不归组
        QToolButton* pMktBtn = pBar->addSingleDropdown(QStringLiteral("市场"),
            { QStringLiteral("股票"), QStringLiteral("期货"), QStringLiteral("期权") }, 0, 0,
            ":/btn_quote/image/svg/button/Quote/tk_img_tab_market.svg");
        m_pMktBtn = pMktBtn;

        QMenu* pMktMenu = pMktBtn->menu();
        if (pMktMenu)
        {
            QObject::connect(pMktMenu, &QMenu::triggered, this, [this, pMktMenu](QAction* act) {
                r_int32 nIndex = pMktMenu->actions().indexOf(act);
                if (nIndex >= 0)
                    onMarketDropdownChanged(nIndex);
            });
        }

        // 股票层控件: 分隔符 + 所有股票 + 分类标签 + 所有ETF
        pBar->addSeparator(100000);
        pBar->addDropdown("所有股票",
            { "上海A", "深圳A", "北京A" },
            { true, true, false }, 100000,
            ":/btn_quote/image/svg/button/Quote/tk_img_tab_all.svg");

        pBar->addSeparator(100000);
        pBar->addTab(ID_TAB_SH_A, "上海A", false,
            ":/btn_quote/image/svg/button/Quote/tk_img_tab_stock.svg");
        pBar->addTab(ID_TAB_SZ_A, "深圳A", false,
            ":/btn_quote/image/svg/button/Quote/tk_img_tab_stock_sz.svg");
        pBar->addTab(ID_TAB_CHUANGYE, "创业板", false,
            ":/btn_quote/image/svg/button/Quote/tk_img_tab_growth.svg");
        pBar->addTab(ID_TAB_KECHUANG, "科创板", false,
            ":/btn_quote/image/svg/button/Quote/tk_img_tab_star.svg");
        pBar->addTab(ID_TAB_BOND, "可转债", false,
            ":/btn_quote/image/svg/button/Quote/tk_img_tab_bond.svg");
        pBar->addTab(ID_TAB_INDEX, "指数", false,
            ":/btn_quote/image/svg/button/Quote/tk_img_tab_index.svg");
        pBar->selectTab(0);

        pBar->addSeparator(100000);
        QToolButton* pEtfBtn = pBar->addDropdown("所有ETF",
            { "场内ETF", "跨境ETF", "货币ETF", "商品ETF" },
            { true, false, false, false }, 100000,
            ":/btn_quote/image/svg/button/Quote/tk_img_tab_etf.svg");

        // ── 过滤值存入数组 ──
        tkq::TKSecuClass (*makeFilter)(r_uint64, r_uint64, r_uint64) = [](r_uint64 major, r_uint64 market, r_uint64 board) {
            tkq::SecurityType t;
            t.setMajorKind(major);
            if (market) t.setMarket(market);
            if (board)  t.setBoard(board);
            return t.value();
        };
        using ST = tkq::SecurityType;
        m_singleTabFilters[0] = makeFilter(ST::MAJOR_KIND_STOCK, ST::MARKET_SH, ST::BOARD_ZHU_BAN_A);
        m_singleTabFilters[1] = makeFilter(ST::MAJOR_KIND_STOCK, ST::MARKET_SZ, ST::BOARD_ZHONG_XIAO_BAN);
        m_singleTabFilters[2] = makeFilter(ST::MAJOR_KIND_STOCK, ST::MARKET_SZ, ST::BOARD_CHUANG_YE_BAN);
        m_singleTabFilters[3] = makeFilter(ST::MAJOR_KIND_STOCK, ST::MARKET_SH, ST::BOARD_KE_CHUANG_BAN);
        m_singleTabFilters[4] = makeFilter(ST::MAJOR_KIND_BOND, 0, 0);
        m_singleTabFilters[5] = makeFilter(ST::MAJOR_KIND_INDEX, 0, 0);
        m_nSingleTabCount = 6;

        if (pEtfBtn)
        {
            QObject::connect(pEtfBtn, &QToolButton::clicked, this, [this, pEtfBtn]() {
                if (pEtfBtn->isChecked())
                {
                    tkq::SecurityType t;
                    t.setMajorKind(tkq::SecurityType::MAJOR_KIND_FUND);
                    setCategoryFilter(t.value());
                }
            });
        }

        // 期货控件组: 6 个交易所标签
        struct FutureMarketDef { r_int32 id; const char* name; };
        static const FutureMarketDef s_futureMarkets[] = {
            { ID_TAB_FUTURE_CFFEX, "中金所" },
            { ID_TAB_FUTURE_SHFE,  "上期所" },
            { ID_TAB_FUTURE_DCE,   "大商所" },
            { ID_TAB_FUTURE_CZCE,  "郑商所" },
            { ID_TAB_FUTURE_INE,   "能源中心" },
            { ID_TAB_FUTURE_GFEX,  "广期所" },
        };
        for (const FutureMarketDef& fm : s_futureMarkets)
            pBar->addTab(fm.id, QString::fromUtf8(fm.name));
        pBar->setLayerVisible(200000, false);

        // 自选股标签（靠最右侧）— 不归层, 始终可见
        pBar->addTabRight(ID_TAB_WATCHLIST, QStringLiteral("自选股"),
            ":/btn_quote/image/svg/button/Quote/tk_img_tab_star.svg");

        applySingleTabFilter(0);
        return pBar;
    }

    void CQuoteStockListPanel::applySingleTabFilter(r_int32 nTabIndex)
    {
        if (nTabIndex < 0 || nTabIndex >= m_nSingleTabCount)
            return;
        setCategoryFilter(m_singleTabFilters[nTabIndex]);
    }

    void CQuoteStockListPanel::onMarketDropdownChanged(r_int32 nIndex)
    {
        // nIndex: 0=股票 1=期货 2=期权 (EMarketDropdown)
        // 市场行: 股票层/期货层
        m_pCategoryBar->setLayerVisible(100000, nIndex == MARKET_DROPDOWN_STOCK);
        m_pCategoryBar->setLayerVisible(200000, nIndex == MARKET_DROPDOWN_FUTURE);

        // 品种行: show/hide 整行
        bool bShowVariety = (nIndex == MARKET_DROPDOWN_FUTURE);
        m_pCategoryBar->setRowVisible(0, bShowVariety);
        static const r_int32 s_vLayers[] = { 200100, 200200, 200300, 200400, 200500, 200600 };
        for (r_int32 layer : s_vLayers)
            m_pCategoryBar->setLayerVisible(layer, false);

        // 高度: 期货模式双排
        r_int32 nBarHeight = bShowVariety ? 68 : 40;
        m_pCategoryBar->setFixedHeight(nBarHeight);
        m_pCategoryBar->resize(m_pCategoryBar->width(), nBarHeight);
        if (m_pContainer)
            m_pContainer->updateWidgetLength(m_pCategoryBar);

        if (nIndex == MARKET_DROPDOWN_STOCK)
            applySingleTabFilter(0);
        else if (nIndex == MARKET_DROPDOWN_FUTURE)
            applyFutureMarketFilter(0);
        else if (nIndex == MARKET_DROPDOWN_OPTION)
        {
            tkq::SecurityType t;
            t.setMajorKind(tkq::SecurityType::MAJOR_KIND_OPTION);
            setCategoryFilter(t.value());
        }
    }

    void CQuoteStockListPanel::applyFutureMarketFilter(r_int32 nTabIndex)
    {
        static const r_int32 s_tabIDs[] = {
            ID_TAB_FUTURE_CFFEX, ID_TAB_FUTURE_SHFE, ID_TAB_FUTURE_DCE,
            ID_TAB_FUTURE_CZCE, ID_TAB_FUTURE_INE, ID_TAB_FUTURE_GFEX
        };
        static const char* s_exchanges[] = { "IF", "SF", "DF", "ZF", "INE", "GF" };
        if (nTabIndex < 0 || nTabIndex >= 6)
            return;

        m_strCurrentExchange = QString::fromLatin1(s_exchanges[nTabIndex]);

        // 选中对应市场标签
        r_int32 nBtnIdx = m_pCategoryBar->findTabIndex(s_tabIDs[nTabIndex]);
        if (nBtnIdx >= 0)
            m_pCategoryBar->selectTab(nBtnIdx);

        // 联动品种行: 隐藏所有品种层, 只显示当前交易所的
        static const r_int32 s_vLayers[] = { 200100, 200200, 200300, 200400, 200500, 200600 };
        for (r_int32 i = 0; i < 6; ++i)
            m_pCategoryBar->setLayerVisible(s_vLayers[i], i == nTabIndex);

        // 重置到"全部"
        m_pCategoryBar->selectTab(0);

        if (m_pSnapshotWidget)
            m_pSnapshotWidget->setFutureMarket(m_strCurrentExchange);
    }

    void CQuoteStockListPanel::setMarketDropdownIndex(r_int32 nIndex)
    {
        if (!m_pMktBtn)
            return;

        QMenu* pMenu = m_pMktBtn->menu();
        if (pMenu)
        {
            const QList<QAction*>& acts = pMenu->actions();
            for (r_int32 i = 0; i < acts.size(); ++i)
                acts[i]->setChecked(i == nIndex);
            if (nIndex >= 0 && nIndex < acts.size())
                m_pMktBtn->setText(acts[nIndex]->text());
        }

        onMarketDropdownChanged(nIndex);
    }

}
