#include "CQuoteStockListPanel.h"
#include "CHpfFutureListTable.h"
#include "CQuoteSnapshotWidget.h"
#include <Client/ClientManager/CClientManager.h>
#include <DataCenter/CWatchlistManager.h>
#include <utils/Log/CLogCenter.h>
#include <Env/CUserSettings.h>
#include <Quote/tks_QuoteStructs.h>
#include <UiResource/CThemeDef.h>
#include <UiResource/CThemeManager.h>
#include <QWidget/BaseWidget/CMenu.h>
#include <QWidget/BaseWidget/CToolButton.h>
#include <QWidget/BaseWidget/CWidget.h>
#include <QWidget/BaseWidget/CWidgetList.h>
#include <QWidget/CustomWidget/CFilterTabBar.h>
#include <quoter/SecurityCategory.h>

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

    r_int32 CQuoteStockListPanel::getMarketDropdownIndex() const
    {
        if (!m_pMktBtn)
            return 0;
        QMenu* pMenu = m_pMktBtn->menu();
        if (pMenu)
        {
            const QList<QAction*>& acts = pMenu->actions();
            for (r_int32 i = 0; i < acts.size(); ++i)
                if (acts[i]->isChecked())
                    return i;
        }
        return 0;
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
            // 品种标签 (品种行): "全部期货"/"全部期权" 或具体品种
            if (nSenderID == ID_VARIETY_ALL_FUTURE)
            {
                if (m_pSnapshotWidget)
                    m_pSnapshotWidget->setFutureMarket(m_strCurrentExchange, tkc::FVF_FUTURE);
                return true;
            }
            if (nSenderID == ID_VARIETY_ALL_OPTION)
            {
                if (m_pSnapshotWidget)
                    m_pSnapshotWidget->setFutureMarket(m_strCurrentExchange, tkc::FVF_FUTURE_OPTION);
                return true;
            }
            if (nSenderID == ID_VARIETY_SPREAD)
            {
                if (m_pSnapshotWidget)
                    m_pSnapshotWidget->setFutureMarket(m_strCurrentExchange, tkc::FVF_SPREAD);
                return true;
            }
            if (nSenderID > ID_VARIETY_ALL_OPTION)
            {
                // 套利品种标签
                QMap<r_int32, QPair<QString,QString> >::iterator itSp = m_spreadTabMap.find(nSenderID);
                if (itSp != m_spreadTabMap.end() && m_pSnapshotWidget)
                    m_pSnapshotWidget->setFutureMarket(itSp.value().first, tkc::FVF_SPREAD, itSp.value().second);
                else
                {
                    // 常规品种标签
                    QMap<r_int32, QPair<QString,r_int32> >::iterator it = m_varietyTabMap.find(nSenderID);
                    if (it != m_varietyTabMap.end() && m_pSnapshotWidget)
                        m_pSnapshotWidget->setFutureMarket(it.value().first, it.value().second);
                }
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

        // 数据加载延迟到下一个事件循环, 避免构造时同步加载 1500+ 股票卡顿
        QTimer::singleShot(0, this, [this]() { setMarketDropdownIndex(MARKET_DROPDOWN_STOCK); });
    }

    // 品种定义 (按交易所) — isOption 默认 false (期货), true 为期权
    struct VarietyDef { const char* code; const char* name; bool isOption; };
    // 品种定义必须与 CHpfFutureListTable.cpp 中的 s_*Codes 数组完全一致 (顺序+数量)
    static const VarietyDef s_cffexVar[] = {
        {"IF","沪深300"},{"IH","上证50"},{"IC","中证500"},{"IM","中证1000"},
        {"T","十年国债"},{"TF","五年国债"},{"TS","二年国债"},{"TL","三十年国债"},
        {"IO","沪深300期权",true},{"HO","上证50期权",true},{"MO","中证1000期权",true}};
    static const VarietyDef s_shfeVar[] = {
        {"CU","铜"},{"AL","铝"},{"ZN","锌"},{"PB","铅"},{"NI","镍"},{"SN","锡"},{"AU","黄金"},{"AG","白银"},
        {"RB","螺纹钢"},{"HC","热轧卷板"},{"SS","不锈钢"},{"FU","燃料油"},{"BU","沥青"},{"RU","橡胶"},{"SP","纸浆"},{"AO","氧化铝"},{"BR","丁二烯橡胶"},
        {"WR","线材"},{"AD","铸造铝合金"},{"OP","胶版印刷纸"},
        {"CU","铜期权",true},{"AL","铝期权",true},{"ZN","锌期权",true},{"AU","黄金期权",true},{"AG","白银期权",true},
        {"RB","螺纹钢期权",true},{"RU","橡胶期权",true},{"SN","锡期权",true},{"NI","镍期权",true},
        {"PB","铅期权",true},{"HC","热轧卷板期权",true},{"SS","不锈钢期权",true},{"BU","沥青期权",true},
        {"FU","燃料油期权",true},{"SP","纸浆期权",true},{"AO","氧化铝期权",true},{"BR","丁二烯橡胶期权",true},
        {"AD","铸造铝合金期权",true},{"OP","胶版印刷纸期权",true}};
    static const VarietyDef s_dceVar[] = {
        {"A","豆一"},{"M","豆粕"},{"Y","豆油"},{"P","棕榈油"},{"C","玉米"},{"CS","玉米淀粉"},
        {"JD","鸡蛋"},{"L","塑料"},{"V","PVC"},{"PP","聚丙烯"},{"J","焦炭"},{"JM","焦煤"},
        {"I","铁矿石"},{"EG","乙二醇"},{"EB","苯乙烯"},{"PG","液化气"},
        {"LH","生猪"},{"B","黄大豆2号"},{"RR","粳米"},
        {"LG","原木"},{"FB","纤维板"},{"BB","胶合板"},{"BZ","纯苯"},
        {"M","豆粕期权",true},{"C","玉米期权",true},{"A","豆一期权",true},{"P","棕榈油期权",true},{"Y","豆油期权",true},
        {"PP","聚丙烯期权",true},{"L","塑料期权",true},{"V","PVC期权",true},{"PG","液化气期权",true},
        {"J","焦炭期权",true},{"JM","焦煤期权",true},{"I","铁矿石期权",true},{"CS","玉米淀粉期权",true},
        {"JD","鸡蛋期权",true},{"EB","苯乙烯期权",true},{"EG","乙二醇期权",true},{"LH","生猪期权",true},
        {"B","黄大豆2号期权",true},
        {"LG","原木期权",true},{"BZ","纯苯期权",true}};
    static const VarietyDef s_czceVar[] = {
        {"SR","白糖"},{"CF","棉花"},{"TA","PTA"},{"MA","甲醇"},{"OI","菜油"},{"RM","菜粕"},
        {"SF","硅铁"},{"SM","锰硅"},{"FG","玻璃"},{"AP","苹果"},{"CJ","红枣"},{"UR","尿素"},
        {"SA","纯碱"},{"PF","短纤"},{"SH","烧碱"},
        {"CY","棉纱"},{"PK","花生"},{"PX","对二甲苯"},
        {"ZC","动力煤"},{"PM","普麦"},{"RI","早籼稻"},{"PR","瓶片"},{"WH","强麦"},{"JR","粳稻"},{"RS","菜籽"},{"SO","油菜籽"},{"PL","PL"},{"LR","粳米"},
        {"SR","白糖期权",true},{"CF","棉花期权",true},{"TA","PTA期权",true},{"MA","甲醇期权",true},
        {"OI","菜油期权",true},{"RM","菜粕期权",true},{"SF","硅铁期权",true},{"SM","锰硅期权",true},
        {"FG","玻璃期权",true},{"AP","苹果期权",true},{"CJ","红枣期权",true},{"UR","尿素期权",true},
        {"SA","纯碱期权",true},{"PF","短纤期权",true},{"SH","烧碱期权",true},
        {"PK","花生期权",true},{"PX","对二甲苯期权",true},
        {"ZC","动力煤期权",true},{"PL","PL期权",true},{"PR","瓶片期权",true},{"SO","油菜籽期权",true}};
    static const VarietyDef s_ineVar[] = {
        {"SC","原油"},{"LU","低硫燃油"},{"BC","国际铜"},{"NR","20号胶"},{"EC","集运指数"},
        {"SC","原油期权",true},{"LU","低硫燃油期权",true},{"BC","国际铜期权",true},{"NR","20号胶期权",true}};
    static const VarietyDef s_gfexVar[] = {
        {"SI","工业硅"},{"LC","碳酸锂"},{"PD","铂"},{"PT","钯"},{"PS","多晶硅"},{"LI","氢氧化锂"},
        {"SI","工业硅期权",true},{"LC","碳酸锂期权",true},{"PD","铂期权",true},{"PT","钯期权",true},{"PS","多晶硅期权",true},{"LI","氢氧化锂期权",true}};

    // 套利品种定义 (仅 CZCE 有跨品种套利)
    struct SpreadDef { const char* varietyCode; const char* name; };
    static const SpreadDef s_czceSpreads[] = {
        {"IPS CF&CY", "棉花&棉纱"},
        {"IPS FG&SA", "玻璃&纯碱"},
        {"IPS SF&SM", "硅铁&锰硅"},
        {"IPS TA&PF", "PTA&短纤"},
        {"IPS TA&PR", "PTA&PR"},
        {"IPS TA&PX", "PTA&PX"},
    };
    static const r_int32 s_czceSpreadCount = (r_int32)(sizeof(s_czceSpreads)/sizeof(s_czceSpreads[0]));

    void CQuoteStockListPanel::ensureFutureTabsCreated()
    {
        if (m_bFutureTabsCreated || !m_pCategoryBar)
            return;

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

        // 品种标签属于第一行 (当前行已是第二行市场行, 切回第0行再追加)
        m_pCategoryBar->setCurrentRow(0);

        for (r_int32 i = 0; i < 6; ++i)
        {
            r_int32 nLayerBase = s_varietyLayers[i];
            for (r_int32 j = 0; j < s_varSets[i].count; ++j)
            {
                r_int32 nTabID = nLayerBase + 1 + j;
                QString qsLabel = QString::fromLatin1(s_varSets[i].items[j].code) +
                    QStringLiteral(" ") + QString::fromUtf8(s_varSets[i].items[j].name);
                m_pCategoryBar->addTab(nTabID, qsLabel, true);
                m_varietyTabMap[nTabID] = qMakePair(QString::fromLatin1(s_varSets[i].exchange), j);
            }
            m_pCategoryBar->setLayerVisible(nLayerBase, false);
        }

        // 套利品种标签 (仅 CZCE)
        for (r_int32 j = 0; j < s_czceSpreadCount; ++j)
        {
            r_int32 nTabID = ID_VARIETY_SPREAD_BASE + j;
            QString qsLabel = QString::fromUtf8(s_czceSpreads[j].name);
            m_pCategoryBar->addTab(nTabID, qsLabel, true);
            m_spreadTabMap[nTabID] = qMakePair(QStringLiteral("ZF"),
                                                QString::fromLatin1(s_czceSpreads[j].varietyCode));
            m_pCategoryBar->setTabVisible(nTabID, false);
        }

        // 恢复当前行为市场行 (第1行)
        m_pCategoryBar->setCurrentRow(1);
        m_bFutureTabsCreated = true;
    }

    tkb::CFilterTabBar* CQuoteStockListPanel::createCategoryBar()
    {
        tkb::CFilterTabBar* pBar = new tkb::CFilterTabBar();
        pBar->setBackgroundColor(tkb::CLR_WIDGET_Quote);
        pBar->setFixedHeight(36);

        // ── 第一行: 品种行 (仅期货模式可见, 品种 tab 懒创建) ──
        pBar->addTab(ID_VARIETY_ALL_FUTURE, QStringLiteral("全部期货"), true);
        pBar->addTab(ID_VARIETY_ALL_OPTION, QStringLiteral("全部期权"), true);
        pBar->addTab(ID_VARIETY_SPREAD, QStringLiteral("套利合约"), true);

        // 期货品种 tab (~75个) 和套利 tab (~10个) 延迟到 ensureFutureTabsCreated() 中创建
        pBar->setRowVisible(0, false);

        // 启用品种行滚动箭头 (标签过多时左右滚动)
        pBar->setScrollableRow(0);

        // ── 第二行: 市场行 ──
        pBar->newRow();

        // 市场类型单选下拉 — 始终可见, 不归组
        tkb::CToolButton* pMktBtn = static_cast<tkb::CToolButton*>(pBar->addSingleDropdown(QStringLiteral("市场"),
            { QStringLiteral("股票"), QStringLiteral("期货"), QStringLiteral("股票期权") }, 0, 0,
            ":/btn_quote/image/svg/Quote/tk_img_tab_market.svg"));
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
            ":/btn_quote/image/svg/Quote/tk_img_tab_all.svg");

        pBar->addSeparator(100000);
        pBar->addTab(ID_TAB_SH_A, "上海A", false,
            ":/btn_quote/image/svg/Quote/tk_img_tab_stock.svg");
        pBar->addTab(ID_TAB_SZ_A, "深圳A", false,
            ":/btn_quote/image/svg/Quote/tk_img_tab_stock_sz.svg");
        pBar->addTab(ID_TAB_CHUANGYE, "创业板", false,
            ":/btn_quote/image/svg/Quote/tk_img_tab_growth.svg");
        pBar->addTab(ID_TAB_KECHUANG, "科创板", false,
            ":/btn_quote/image/svg/Quote/tk_img_tab_star.svg");
        pBar->addTab(ID_TAB_BOND, "可转债", false,
            ":/btn_quote/image/svg/Quote/tk_img_tab_bond.svg");
        pBar->addTab(ID_TAB_INDEX, "指数", false,
            ":/btn_quote/image/svg/Quote/tk_img_tab_index.svg");
        pBar->selectTab(0);

        pBar->addSeparator(100000);
        tkb::CToolButton* pEtfBtn = static_cast<tkb::CToolButton*>(pBar->addDropdown("所有ETF",
            { "场内ETF", "跨境ETF", "货币ETF", "商品ETF" },
            { true, false, false, false }, 100000,
            ":/btn_quote/image/svg/Quote/tk_img_tab_etf.svg"));

        // ── 过滤值存入数组 ──
        tkq::TKSecuClass (*makeFilter)(r_uint64, r_uint64, r_uint64) = [](r_uint64 major, r_uint64 market, r_uint64 minor) {
            tkq::SecurityType t;
            t.setMajorKind(major);
            if (market) t.setMarket(market);
            if (minor)  t.setMinorKind(minor);
            return t.value();
        };
        using ST = tkq::SecurityType;
        m_singleTabFilters[0] = makeFilter(ST::MAJOR_KIND_STOCK, ST::MARKET_SH, ST::STOCK_MAIN_A);
        m_singleTabFilters[1] = makeFilter(ST::MAJOR_KIND_STOCK, ST::MARKET_SZ, ST::STOCK_SME);
        m_singleTabFilters[2] = makeFilter(ST::MAJOR_KIND_STOCK, ST::MARKET_SZ, ST::STOCK_CHINEXT);
        m_singleTabFilters[3] = makeFilter(ST::MAJOR_KIND_STOCK, ST::MARKET_SH, ST::STOCK_STAR);
        m_singleTabFilters[4] = makeFilter(ST::MAJOR_KIND_BOND, 0, 0);
        m_singleTabFilters[5] = makeFilter(ST::MAJOR_KIND_INDEX, 0, 0);
        m_nSingleTabCount = 6;

        if (pEtfBtn)
        {
            QObject::connect(pEtfBtn, &tkb::CToolButton::clicked, this, [this, pEtfBtn]() {
                if (pEtfBtn->isChecked())
                {
                    tkq::SecurityType t;
                    t.setMajorKind(tkq::SecurityType::MAJOR_KIND_ETF);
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
            ":/btn_quote/image/svg/Quote/tk_img_tab_star.svg");

        // 不在这里调 applySingleTabFilter(0), 由 createUi() 的 QTimer::singleShot(0) 统一触发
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
        // 同步全局安全域, 状态栏据此切换指数显示
        if (nIndex == MARKET_DROPDOWN_STOCK)
            tksc::CClientManager::instance()->setSecurityDomain(tkq::TKSD_EQUITY);
        else if (nIndex == MARKET_DROPDOWN_FUTURE)
            tksc::CClientManager::instance()->setSecurityDomain(tkq::TKSD_FUTURE);
        else if (nIndex == MARKET_DROPDOWN_OPTION)
            tksc::CClientManager::instance()->setSecurityDomain(tkq::TKSD_OPTION);

        // 市场行: 股票层/期货层
        m_pCategoryBar->beginBatchUpdate();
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
        {
            m_bOptionMode = false;
            ensureFutureTabsCreated();  // 首次切期货时才创建品种 tab
            applyFutureMarketFilter(0);
        }
        else if (nIndex == MARKET_DROPDOWN_OPTION)
        {
            // 股票期权: 切换到股票表格, 按 MAJOR_KIND_STOCK_OPTION 过滤
            m_bOptionMode = false;
            if (m_pSnapshotWidget)
                m_pSnapshotWidget->setCategoryFilter(
                    static_cast<tkq::TKSecuClass>(tkq::SecurityType::MAJOR_KIND_STOCK_OPTION));
        }
        m_pCategoryBar->endBatchUpdate();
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
        m_pCategoryBar->beginBatchUpdate();
        static const r_int32 s_vLayers[] = { 200100, 200200, 200300, 200400, 200500, 200600 };
        for (r_int32 i = 0; i < 6; ++i)
            m_pCategoryBar->setLayerVisible(s_vLayers[i], i == nTabIndex);

        // 套利合约标签: 中金所(0)无组合合约, 其余交易所显示
        m_pCategoryBar->setTabVisible(ID_VARIETY_SPREAD, nTabIndex != 0);
        for (QMap<r_int32, QPair<QString,QString> >::iterator it = m_spreadTabMap.begin(); it != m_spreadTabMap.end(); ++it)
            m_pCategoryBar->setTabVisible(it.key(), nTabIndex != 0 && it.value().first == s_exchanges[nTabIndex]);
        m_pCategoryBar->endBatchUpdate();

        // 重置到"全部期货"或"全部期权"
        r_int32 nAllTabID = m_bOptionMode ? ID_VARIETY_ALL_OPTION : ID_VARIETY_ALL_FUTURE;
        r_int32 nAllIdx = m_pCategoryBar->findTabIndex(nAllTabID);
        if (nAllIdx >= 0)
            m_pCategoryBar->selectTab(nAllIdx);

        if (m_pSnapshotWidget)
            m_pSnapshotWidget->setFutureMarket(m_strCurrentExchange, m_bOptionMode ? tkc::FVF_FUTURE_OPTION : tkc::FVF_FUTURE);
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
