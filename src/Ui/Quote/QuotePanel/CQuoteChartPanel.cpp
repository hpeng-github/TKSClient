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
#include <quoter/QuoteMeta.h>
#include <quoter/SecurityCategory.h>
#include <Client/ClientManager/CClientManager.h>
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

    void CQuoteChartPanel::enterChartMode(r_uint64 uKey, const std::string& strMarket, r_int32 nMarketDropdownIndex)
    {
        ensureDetailPage();   // 延迟创建详情页（首次进入时才创建）

        tkd::CInstrumentCenter* pCenter = tkd::CInstrumentCenter::instance();
        if (!pCenter) return;

        // 从 market 明确判断合约类型, 直接调对应的查询方法 (不试错)
        // strMarket 为空时默认走股票分支 (搜索对话框场景, 仅查股票)
        tks::CInstrumentDetailPtr ptrIns;
        if (!strMarket.empty() && isFutureMarket(strMarket))
            ptrIns = pCenter->getFutureInstrument(uKey);
        else
            ptrIns = pCenter->getInstrument(uKey);

        // 先更新盘口和关联列表 (轻量, 秒切)
        if (m_pOrderBookPanel)
            m_pOrderBookPanel->setStock(uKey, strMarket);
        if (m_pRelatedListPanel)
        {
                    // 期货/期权没有关联ETF和成分股
            if (isFutureMarket(strMarket))
                m_pRelatedListPanel->hideForNonStock();
            else
                m_pRelatedListPanel->setStock(uKey);
        }

        // 再更新K线 (可能包含网络订阅, 较重)
        if (ptrIns && m_pKLineWidget)
        {
            m_pKLineWidget->setInstrument(ptrIns);

            // 退订上一个合约的分时和日线 (setInstrument 内部已订阅新合约, 此处仅退订旧合约)
            if (m_uPrevTimeShareKey != 0 && m_uPrevTimeShareKey != uKey)
            {
                pCenter->subscribeTimeShare(m_strPrevMarket, m_strPrevCode, false);
                pCenter->subscribeDailyKLine(m_strPrevMarket, m_strPrevCode, false);
            }
            m_uPrevTimeShareKey = uKey;
            m_strPrevMarket = strMarket;
            m_strPrevCode = ptrIns->m_stock.m_strInstrumentID;
        }

        // 简表菜单选中与主列表保持一致 (仅首次进入详情页时同步, nMarketDropdownIndex < 0 表示已在详情页, 跳过)
        // 搜索框场景: 主列表可能在期货模式, 但搜到的是股票, 以合约类型修正
        if (ptrIns && m_pCompactMktBtn && nMarketDropdownIndex >= 0)
        {
            r_int32 nIdx = nMarketDropdownIndex;
            if (nIdx == MARKET_DROPDOWN_FUTURE && !isFutureMarket(strMarket))
                nIdx = MARKET_DROPDOWN_STOCK;  // 期货模式下搜股票, 回退到股票
            setCompactMarketIndex(nIdx);
            if (nIdx == MARKET_DROPDOWN_FUTURE && isFutureMarket(strMarket))
                selectCompactExchange(strMarket);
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
            // 分类标签 (上海A/深圳A/创业板/科创板/可转债/指数)
            if (nSenderID >= ID_COMPACT_SH_A && nSenderID <= ID_COMPACT_INDEX)
            {
                applyCompactTabFilter((nSenderID - ID_COMPACT_SH_A) / 100);
                return true;
            }
            // 期货市场标签 (中金所/上期所/大商所/郑商所/能源中心/广期所)
            if (nSenderID >= ID_COMPACT_FUTURE_CFFEX && nSenderID <= ID_COMPACT_FUTURE_GFEX && (nSenderID % 100 == 0))
            {
                static const char* s_exchanges[] = { "IF", "SF", "DF", "ZF", "INE", "GF" };
                r_int32 nIdx = (nSenderID - ID_COMPACT_FUTURE_CFFEX) / 100;
                m_strCompactExchange = QString::fromLatin1(s_exchanges[nIdx]);

                // 联动品种行: 隐藏所有品种层, 只显示当前交易所的
                m_pCompactListBar->beginBatchUpdate();
                static const r_int32 s_vLayers[] = { 200100, 200200, 200300, 200400, 200500, 200600 };
                for (r_int32 i = 0; i < 6; ++i)
                    m_pCompactListBar->setLayerVisible(s_vLayers[i], i == nIdx);

                // 套利合约标签: 中金所(0)无组合合约, 其余交易所显示
                m_pCompactListBar->setTabVisible(ID_COMPACT_VARIETY_SPREAD, nIdx != 0);
                for (auto it = m_compactSpreadTabMap.begin(); it != m_compactSpreadTabMap.end(); ++it)
                    m_pCompactListBar->setTabVisible(it.key(), nIdx != 0 && it.value().first == s_exchanges[nIdx]);
                m_pCompactListBar->endBatchUpdate();

                // 品种行选中 "全部期货" 或 "全部期权"
                r_int32 nAllTabID = m_bOptionMode ? ID_COMPACT_VARIETY_ALL_OPTION : ID_COMPACT_VARIETY_ALL_FUTURE;
                r_int32 nAllIdx = m_pCompactListBar->findTabIndex(nAllTabID);
                if (nAllIdx >= 0)
                    m_pCompactListBar->selectTab(nAllIdx);

                if (m_pCompactListPanel)
                    m_pCompactListPanel->setFutureMarketFilter(m_strCompactExchange,
                        m_bOptionMode ? tkc::FVF_FUTURE_OPTION : tkc::FVF_FUTURE);
                return true;
            }
            // 品种行: "全部期货"/"全部期权"/"套利合约" 或具体品种
            if (nSenderID == ID_COMPACT_VARIETY_ALL_FUTURE)
            {
                m_bOptionMode = false;
                if (m_pCompactListPanel)
                    m_pCompactListPanel->setFutureMarketFilter(m_strCompactExchange, tkc::FVF_FUTURE);
                return true;
            }
            if (nSenderID == ID_COMPACT_VARIETY_ALL_OPTION)
            {
                m_bOptionMode = true;
                if (m_pCompactListPanel)
                    m_pCompactListPanel->setFutureMarketFilter(m_strCompactExchange, tkc::FVF_FUTURE_OPTION);
                return true;
            }
            if (nSenderID == ID_COMPACT_VARIETY_SPREAD)
            {
                if (m_pCompactListPanel)
                    m_pCompactListPanel->setFutureMarketFilter(m_strCompactExchange, tkc::FVF_SPREAD);
                return true;
            }
            if (nSenderID > ID_COMPACT_VARIETY_ALL_OPTION)
            {
                // 套利品种标签
                QMap<r_int32, QPair<QString,QString>>::iterator itSp = m_compactSpreadTabMap.find(nSenderID);
                if (itSp != m_compactSpreadTabMap.end() && m_pCompactListPanel)
                    m_pCompactListPanel->setFutureMarketFilter(itSp.value().first, tkc::FVF_SPREAD, itSp.value().second);
                else
                {
                    // 期权品种标签 → FVF_FUTURE_OPTION + 品种码
                    QMap<r_int32, QPair<QString,QString>>::iterator itOpt = m_compactOptionVarietyTabMap.find(nSenderID);
                    if (itOpt != m_compactOptionVarietyTabMap.end() && m_pCompactListPanel)
                        m_pCompactListPanel->setFutureMarketFilter(itOpt.value().first, tkc::FVF_FUTURE_OPTION, itOpt.value().second);
                    else
                    {
                        // 期货品种标签 → FVF_FUTURE + 品种码
                        QMap<r_int32, QPair<QString,QString>>::iterator it = m_compactVarietyTabMap.find(nSenderID);
                        if (it != m_compactVarietyTabMap.end() && m_pCompactListPanel)
                            m_pCompactListPanel->setFutureMarketFilter(it.value().first, tkc::FVF_FUTURE, it.value().second);
                    }
                }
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

        // 初始尺寸：左精简列表310 | 右盘口300 | 中间K线取剩余全部
        pHSplitter->setSizes({ 340, 650, 300 });
        pHSplitter->setStretchFactor(0, 0);
        pHSplitter->setStretchFactor(1, 1);
        pHSplitter->setStretchFactor(2, 0);
        pVSplitter->setSizes({ 500, 172 });

        m_pDetailHolder->setInnerStretchWidget(pHSplitter);

        // 填充精简合约列表（只需一次）
        if (m_pCompactListPanel)
            m_pCompactListPanel->populateStockList();
    }

    // 品种定义 (按交易所) — 与 CQuoteStockListPanel 完全一致 (含期权/套利)
    struct VarietyDef { const char* code; const char* name; bool isOption; };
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

    tkb::CFilterTabBar* CQuoteChartPanel::createCompactListBar()
    {
        tkb::CFilterTabBar* pBar = new tkb::CFilterTabBar();
        pBar->setBackgroundColor(tkb::CLR_WIDGET_Quote);
        pBar->setFixedHeight(36);

        // ── 第一行: 品种行 (仅期货模式可见) ──
        pBar->addTab(ID_COMPACT_VARIETY_ALL_FUTURE, QStringLiteral("全部期货"), true);
        pBar->addTab(ID_COMPACT_VARIETY_ALL_OPTION, QStringLiteral("全部期权"), true);
        pBar->addTab(ID_COMPACT_VARIETY_SPREAD, QStringLiteral("套利合约"), true);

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
                QPair<QString,QString> entry = qMakePair(QString::fromLatin1(s_varSets[i].exchange),
                                                         QString::fromLatin1(s_varSets[i].items[j].code));
                // 期权品种和期货品种分开存储, 过滤时区分
                if (s_varSets[i].items[j].isOption)
                    m_compactOptionVarietyTabMap[nTabID] = entry;
                else
                    m_compactVarietyTabMap[nTabID] = entry;
            }
            pBar->setLayerVisible(nLayerBase, false);
        }

        // 套利品种标签 (仅 CZCE), 追加到 CZCE 层 (2004xx 范围, 200490+ 避免与常规品种冲突)
        for (r_int32 j = 0; j < s_czceSpreadCount; ++j)
        {
            r_int32 nTabID = ID_COMPACT_VARIETY_SPREAD_BASE + j;  // 200700+
            QString qsLabel = QString::fromUtf8(s_czceSpreads[j].name);
            pBar->addTab(nTabID, qsLabel, true);
            m_compactSpreadTabMap[nTabID] = qMakePair(QStringLiteral("ZF"),
                                                QString::fromLatin1(s_czceSpreads[j].varietyCode));
            pBar->setTabVisible(nTabID, false);
        }

        pBar->setRowVisible(0, false);

        // 启用品种行滚动箭头 (标签过多时左右滚动)
        pBar->setScrollableRow(0);

        // ── 第二行: 市场行 ──
        pBar->newRow();

        // 市场类型单选下拉 — 始终可见, 不归组
        QToolButton* pMktBtn = pBar->addSingleDropdown(QStringLiteral("市场"),
            { QStringLiteral("股票"), QStringLiteral("期货"), QStringLiteral("股票期权") }, 0, 0,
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

        // 股票层控件: 分隔符 + 所有股票 + 分类标签 + 所有ETF
        pBar->addSeparator(100000);
        pBar->addDropdown("所有股票",
            { "上海A", "深圳A", "北京A" },
            { true, true, false }, 100000,
            ":/btn_quote/image/svg/button/Quote/tk_img_tab_all.svg");

        pBar->addSeparator(100000);
        pBar->addTab(ID_COMPACT_SH_A, "上海A", false,
            ":/btn_quote/image/svg/button/Quote/tk_img_tab_stock.svg");
        pBar->addTab(ID_COMPACT_SZ_A, "深圳A", false,
            ":/btn_quote/image/svg/button/Quote/tk_img_tab_stock_sz.svg");
        pBar->addTab(ID_COMPACT_CHUANGYE, "创业板", false,
            ":/btn_quote/image/svg/button/Quote/tk_img_tab_growth.svg");
        pBar->addTab(ID_COMPACT_KECHUANG, "科创板", false,
            ":/btn_quote/image/svg/button/Quote/tk_img_tab_star.svg");
        pBar->addTab(ID_COMPACT_BOND, "可转债", false,
            ":/btn_quote/image/svg/button/Quote/tk_img_tab_bond.svg");
        pBar->addTab(ID_COMPACT_INDEX, "指数", false,
            ":/btn_quote/image/svg/button/Quote/tk_img_tab_index.svg");
        pBar->selectTab(0);

        pBar->addSeparator(100000);
        QToolButton* pEtfBtn = pBar->addDropdown("所有ETF",
            { "场内ETF", "跨境ETF", "货币ETF", "商品ETF" },
            { true, false, false, false }, 100000,
            ":/btn_quote/image/svg/button/Quote/tk_img_tab_etf.svg");

        // ── 过滤值存入数组 ──
        tkq::TKSecuClass (*makeFilter)(r_uint64, r_uint64, r_uint64) = [](r_uint64 major, r_uint64 market, r_uint64 minor) {
            tkq::SecurityType t;
            t.setMajorKind(major);
            if (market) t.setMarket(market);
            if (minor)  t.setMinorKind(minor);
            return t.value();
        };
        using ST = tkq::SecurityType;
        m_compactTabFilters[0] = makeFilter(ST::MAJOR_KIND_STOCK, ST::MARKET_SH, ST::STOCK_MAIN_A);
        m_compactTabFilters[1] = makeFilter(ST::MAJOR_KIND_STOCK, ST::MARKET_SZ, ST::STOCK_SME);
        m_compactTabFilters[2] = makeFilter(ST::MAJOR_KIND_STOCK, ST::MARKET_SZ, ST::STOCK_CHINEXT);
        m_compactTabFilters[3] = makeFilter(ST::MAJOR_KIND_STOCK, ST::MARKET_SH, ST::STOCK_STAR);
        m_compactTabFilters[4] = makeFilter(ST::MAJOR_KIND_BOND, 0, 0);
        m_compactTabFilters[5] = makeFilter(ST::MAJOR_KIND_INDEX, 0, 0);
        m_nCompactTabCount = 6;

        if (pEtfBtn)
        {
            QObject::connect(pEtfBtn, &QToolButton::clicked, this, [this, pEtfBtn]() {
                if (pEtfBtn->isChecked())
                {
                    tkq::SecurityType t;
                    t.setMajorKind(tkq::SecurityType::MAJOR_KIND_ETF);
                    if (m_pCompactListPanel)
                        m_pCompactListPanel->setCompactCategoryFilter(t.value());
                }
            });
        }

        // 期货控件组: 6 个交易所标签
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

        // (简表无自选股标签)

        applyCompactTabFilter(0);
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
        // 同步全局安全域, 状态栏据此切换指数显示
        if (nIndex == MARKET_DROPDOWN_STOCK)
            tksc::CClientManager::instance()->setSecurityDomain(tkq::TKSD_EQUITY);
        else if (nIndex == MARKET_DROPDOWN_FUTURE)
            tksc::CClientManager::instance()->setSecurityDomain(tkq::TKSD_FUTURE);
        else if (nIndex == MARKET_DROPDOWN_OPTION)
            tksc::CClientManager::instance()->setSecurityDomain(tkq::TKSD_OPTION);

        // 市场行: 股票层/期货层
        m_pCompactListBar->beginBatchUpdate();
        m_pCompactListBar->setLayerVisible(100000, nIndex == MARKET_DROPDOWN_STOCK);
        m_pCompactListBar->setLayerVisible(200000, nIndex == MARKET_DROPDOWN_FUTURE);

        // 品种行: show/hide 整行
        bool bShowVariety = (nIndex == MARKET_DROPDOWN_FUTURE);
        m_pCompactListBar->setRowVisible(0, bShowVariety);
        static const r_int32 s_vLayers[] = { 200100, 200200, 200300, 200400, 200500, 200600 };
        for (r_int32 layer : s_vLayers)
            m_pCompactListBar->setLayerVisible(layer, false);

        // 高度: 期货模式双排
        r_int32 nBarHeight = bShowVariety ? 68 : 40;
        m_pCompactListBar->setFixedHeight(nBarHeight);
        m_pCompactListBar->resize(m_pCompactListBar->width(), nBarHeight);
        if (m_pContainer)
            m_pContainer->updateWidgetLength(m_pCompactListBar);

        if (m_pCompactListPanel)
            m_pCompactListPanel->setLocalMarketType(nIndex);

        if (nIndex == MARKET_DROPDOWN_STOCK)
            applyCompactTabFilter(0);
        else if (nIndex == MARKET_DROPDOWN_FUTURE)
        {
            m_bOptionMode = false;
            // 选中第一个期货交易所 (中金所) 并联动品种行
            static const r_int32 s_compactTabIDs[] = {
                ID_COMPACT_FUTURE_CFFEX, ID_COMPACT_FUTURE_SHFE, ID_COMPACT_FUTURE_DCE,
                ID_COMPACT_FUTURE_CZCE, ID_COMPACT_FUTURE_INE, ID_COMPACT_FUTURE_GFEX
            };
            r_int32 nBtnIdx = m_pCompactListBar->findTabIndex(s_compactTabIDs[0]);
            if (nBtnIdx >= 0)
                m_pCompactListBar->selectTab(nBtnIdx);

            m_strCompactExchange = QStringLiteral("IF");
            m_pCompactListBar->setLayerVisible(200100, true);
            // 中金所无套利合约, 隐藏套利标签和套利品种标签
            m_pCompactListBar->setTabVisible(ID_COMPACT_VARIETY_SPREAD, false);
            for (auto it = m_compactSpreadTabMap.begin(); it != m_compactSpreadTabMap.end(); ++it)
                m_pCompactListBar->setTabVisible(it.key(), false);
            // 品种行选中 "全部期货"
            r_int32 nAllIdx = m_pCompactListBar->findTabIndex(ID_COMPACT_VARIETY_ALL_FUTURE);
            if (nAllIdx >= 0)
                m_pCompactListBar->selectTab(nAllIdx);
            if (m_pCompactListPanel)
                m_pCompactListPanel->setFutureMarketFilter(QStringLiteral("IF"), tkc::FVF_FUTURE);
        }
        else if (nIndex == MARKET_DROPDOWN_OPTION)
        {
            // 股票期权: 切换到股票表格, 按 MAJOR_KIND_STOCK_OPTION 过滤
            m_bOptionMode = false;
            if (m_pCompactListPanel)
                m_pCompactListPanel->setCompactCategoryFilter(
                    static_cast<tkq::TKSecuClass>(tkq::SecurityType::MAJOR_KIND_STOCK_OPTION));
        }
        m_pCompactListBar->endBatchUpdate();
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

    void CQuoteChartPanel::selectCompactExchange(const std::string& strExchange)
    {
        // 交易所代码 → 期货层标签 ID 和品种层 ID
        struct ExchMap { const char* code; r_int32 nTabID; r_int32 nLayerID; };
        static const ExchMap s_map[] = {
            { "IF",  ID_COMPACT_FUTURE_CFFEX, 200100 },
            { "SF",  ID_COMPACT_FUTURE_SHFE,  200200 },
            { "DF",  ID_COMPACT_FUTURE_DCE,   200300 },
            { "ZF",  ID_COMPACT_FUTURE_CZCE,  200400 },
            { "INE", ID_COMPACT_FUTURE_INE,   200500 },
            { "GF",  ID_COMPACT_FUTURE_GFEX,  200600 },
        };

        r_int32 nTabIndex = -1;
        r_int32 nLayerID = 0;
        QString qsExchange;
        for (r_int32 i = 0; i < 6; ++i)
        {
            if (strExchange == s_map[i].code)
            {
                nTabIndex = i;
                nLayerID = s_map[i].nLayerID;
                qsExchange = QString::fromLatin1(s_map[i].code);
                break;
            }
        }
        if (nTabIndex < 0 || !m_pCompactListBar)
            return;

        m_bOptionMode = false;

        // 隐藏所有品种层, 只显示目标交易所
        m_pCompactListBar->beginBatchUpdate();
        static const r_int32 s_vLayers[] = { 200100, 200200, 200300, 200400, 200500, 200600 };
        for (r_int32 layer : s_vLayers)
            m_pCompactListBar->setLayerVisible(layer, layer == nLayerID);

        // 套利合约标签: 中金所(0)无组合合约, 其余交易所显示
        m_pCompactListBar->setTabVisible(ID_COMPACT_VARIETY_SPREAD, nTabIndex != 0);
        static const char* s_exchanges[] = { "IF", "SF", "DF", "ZF", "INE", "GF" };
        for (auto it = m_compactSpreadTabMap.begin(); it != m_compactSpreadTabMap.end(); ++it)
            m_pCompactListBar->setTabVisible(it.key(), nTabIndex != 0 && it.value().first == s_exchanges[nTabIndex]);
        m_pCompactListBar->endBatchUpdate();

        // 选中交易所标签
        static const r_int32 s_compactTabIDs[] = {
            ID_COMPACT_FUTURE_CFFEX, ID_COMPACT_FUTURE_SHFE, ID_COMPACT_FUTURE_DCE,
            ID_COMPACT_FUTURE_CZCE, ID_COMPACT_FUTURE_INE, ID_COMPACT_FUTURE_GFEX
        };
        r_int32 nBtnIdx = m_pCompactListBar->findTabIndex(s_compactTabIDs[nTabIndex]);
        if (nBtnIdx >= 0)
            m_pCompactListBar->selectTab(nBtnIdx);

        // 品种行选中 "全部期货"
        r_int32 nAllIdx = m_pCompactListBar->findTabIndex(ID_COMPACT_VARIETY_ALL_FUTURE);
        if (nAllIdx >= 0)
            m_pCompactListBar->selectTab(nAllIdx);

        m_strCompactExchange = qsExchange;
        if (m_pCompactListPanel)
            m_pCompactListPanel->setFutureMarketFilter(qsExchange, tkc::FVF_FUTURE);
    }

}
