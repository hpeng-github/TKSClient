#include "CQuoteCompactListPanel.h"
#include <DataCenter/CInstrumentCenter.h>
#include <DataCenter/CQuotePriceCenter.h>
#include <DataCenter/CWatchlistManager.h>
#include <Client/ClientManager/CClientManager.h>
#include <Quote/tks_QuoteStructs.h>
#include <quoter/SecurityCategory.h>
#include <quoter/QuoteFunc.h>
#include <quoter/QuoteMeta.h>
#include <UiResource/CThemeManager.h>
#include <UiResource/CThemeDef.h>
#include <QWidget/BaseWidget/CWidget.h>
#include <QWidget/BaseWidget/CWidgetList.h>
#include <QWidget/BaseWidget/CLineEdit.h>
#include <QWidget/BaseWidget/CStackedWidget.h>
#include <QWidget/BaseWidget/CToolButton.h>
#include <QWidget/BaseWidget/CPushButton.h>
#include <QWidget/CustomWidget/CFilterTabBar.h>
#include <QWidget/BaseTable/CHpfTable.h>
#include <QWidget/BaseTable/CHpfTableModel.h>
#include <QWidget/BaseTable/CTableStruct.h>
#include <QWidget/BaseTable/CTableDef.h>
#include <UiEvent/eventDef.h>
#include <QtWidgets/QPushButton>
#include <QPointer>
#include <QRandomGenerator>
#include <QTime>

// tab 按钮ID
enum CompactTabID
{
    ID_TAB_CONTRACTS = 1,
    ID_TAB_FAVORITES = 2,
    ID_SEARCH_BOX    = 3,
};

// 精简表格列定义
enum ECompactColumn
{
    IDC_Compact_Code = 0,
    IDC_Compact_Name,
    IDC_Compact_LastPrice,
    IDC_Compact_UpDownRate,
    _COUNT_IDC_Compact,
};

// 分类标签按钮 ID (与外层 CQuotePanelManager 对齐, 无"全部"标签)
enum ECompactTabID
{
    ID_TAB_SH_A       = 20,
    ID_TAB_SZ_A,
    ID_TAB_CHUANGYE,
    ID_TAB_KECHUANG,
    ID_TAB_ETF,
    ID_TAB_CONV_BOND,
};

// 行数据 — 合约精简列表
class CHpfCompactData : public tkb::IBaseTableData
{
public:
    QString                 m_qsCode;
    QString                 m_qsName;
    r_uint64                m_uKey;
    double                  m_dLastPrice;
    double                  m_dUpDownRate;

    QString key() override
    {
        return m_qsCode;
    }

    QString getDisplayQString(r_int32 nColID) const override
    {
        // ETF (代码 15/51/52 开头) 用 3 位小数, 股票用 2 位
        r_int32 nDec = (m_qsCode.startsWith("15") || m_qsCode.startsWith("51") || m_qsCode.startsWith("52")) ? 3 : 2;

        switch (nColID)
        {
        case IDC_Compact_Code:       return m_qsCode;
        case IDC_Compact_Name:       return m_qsName;
        case IDC_Compact_LastPrice:  return m_dLastPrice > 0 ? QString::number(m_dLastPrice, 'f', nDec) : QStringLiteral("--");
        case IDC_Compact_UpDownRate: return QString("%1%2%").arg(m_dUpDownRate >= 0 ? "+" : "").arg(m_dUpDownRate, 0, 'f', 2);
        default: return QString();
        }
    }

    tkb::EThemeColor getTextColor(r_int32 nColID) const override
    {
        switch (nColID)
        {
        case IDC_Compact_Code:
            return tkb::CLR_PrimaryNormal;      // 蓝色
        case IDC_Compact_Name:
            return tkb::CLR_Quote_InstrName;  // 合约名称
        case IDC_Compact_LastPrice:
        case IDC_Compact_UpDownRate:
            if (m_dUpDownRate > 0) return tkb::CLR_Price_Up;
            if (m_dUpDownRate < 0) return tkb::CLR_Price_Down;
            return tkb::CLR_Price_Flat;
        default:
            return tkb::CLR_TXT_Normal;
        }
    }

    tkb::EAligns alignFlag(r_int32 nColID) const override
    {
        switch (nColID)
        {
        case IDC_Compact_Code:
        case IDC_Compact_Name:
            return tkb::ALN_CENTER | tkb::ALN_VCENTER;
        default:
            return tkb::ALN_RIGHT | tkb::ALN_VCENTER;
        }
    }
};

// 精简表格 Model
class CHpfCompactModel : public tkb::CHpfTableModel
{
public:
    CHpfCompactModel() : tkb::CHpfTableModel(Qt::AscendingOrder) {}

    r_int32 columnCount() const override { return _COUNT_IDC_Compact; }

    QString columnHeader(r_int32 nColID) const override
    {
        switch (nColID)
        {
        case IDC_Compact_Code:       return QStringLiteral("代码");
        case IDC_Compact_Name:       return QStringLiteral("名称");
        case IDC_Compact_LastPrice:  return QStringLiteral("最新价");
        case IDC_Compact_UpDownRate: return QStringLiteral("涨幅");
        default: return QString();
        }
    }

    QVariant::Type columnType(r_int32 nColID) const override
    {
        if (nColID == IDC_Compact_LastPrice || nColID == IDC_Compact_UpDownRate)
            return QVariant::Double;
        return QVariant::String;
    }

    tkb::EThemeFont columnFont(r_int32 nColID) const override
    {
        return tkb::FNT_QuoteTableContent;
    }

    r_int32 rowHeight() const override { return 26; }

    // 按代码排序（customCompare 用 key() 比较）
    bool isCustomSort() const override { return true; }

    // 行间无间隙，背景色不泄漏
    r_int32 borderWidth() const override { return 0; }

    // borderWidth=0 时行高不应+1，否则行间出现1px背景色泄漏
    r_int32 rowHeightWithLine() const override { return rowHeight(); }
};

// HPF 表格子类 — 暴露 protected setTableModel，统一配色
class CHpfCompactTable : public tkb::CHpfTable
{
public:
    CHpfCompactTable(r_int32 nID, QWidget* parent = nullptr,
        tkb::ETableFlags flags = tkb::TF_TOP_ROW_COMPLETE | tkb::TF_SHOW_PLACEHOLDER)
        : tkb::CHpfTable(nID, parent, flags)
    {
        setBackgroundColor(tkb::CLR_Quote_Canvas);
        setPartBackgroundColor(tkb::IBaseTable::TP_HEADER, tkb::CLR_Quote_Strip);
        setPartBackgroundColor(tkb::IBaseTable::TP_BODY, tkb::CLR_Quote_Canvas);
        // 滚动条背景透明，容器需设底色避免透出白色
        if (m_pBodyWidgetList)
            m_pBodyWidgetList->setBackgroundColor(tkb::CLR_Quote_Canvas);
    }

    void setCompactModel(QSharedPointer<CHpfCompactModel> pModel)
    {
        setTableModel(pModel);  // 派生类可调用基类 protected 方法
    }
};

// 下划线 tab 按钮 — 参考项目风格：选中蓝字+2px蓝线下划线，未选中灰字
class CUnderlineTabButton : public tkb::CToolButton
{
public:
    CUnderlineTabButton(r_int32 nID, QWidget* parent) : tkb::CToolButton(nID, parent)
    {
        setAutoRaise(true);
        setToolButtonStyle(Qt::ToolButtonTextOnly);
        setFixedWidth(72);
        setFixedHeight(36);
        connect(this, &QToolButton::clicked, this, [this](bool bChecked) {
            deliverEvent(tkb::EVT_PUSH_BUTTON_CLICKED, c_nID,
                         static_cast<r_uint64>(bChecked ? 1 : 0), text(), this);
        });
    }
protected:
    void paintEvent(QPaintEvent* e) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::TextAntialiasing);
        p.fillRect(rect(), Qt::transparent);

        bool bChecked = isChecked();
        QColor clrText = bChecked ? TK_CLR(tkb::CLR_Quote_TabActive)
                                  : TK_CLR(tkb::CLR_Quote_TabInactive);

        QFont font = TK_FNT(tkb::FNT_QuoteTableContent);
        font.setWeight(bChecked ? QFont::DemiBold : QFont::Normal);
        p.setFont(font);
        p.setPen(clrText);

        QFontMetrics fm(font);
        r_int32 nTextY = (height() - 2 - fm.height()) / 2 + fm.ascent();
        r_int32 nTextX = (width() - fm.horizontalAdvance(text())) / 2;
        p.drawText(nTextX, nTextY, text());

        if (bChecked)
        {
            p.fillRect(QRect(0, height() - 2, width(), 2), TK_CLR(tkb::CLR_Quote_TabActive));
        }
    }
};

namespace tkc
{
    /************************************************************************/
    /* class CQuoteCompactListPanel                                         */
    /************************************************************************/
    CQuoteCompactListPanel::CQuoteCompactListPanel(QWidget* parent /*= nullptr*/)
        : tkb::IDockableWidget("合约列表", parent)
        , m_pBtnContracts(nullptr)
        , m_pBtnFavorites(nullptr)
        , m_pBtnMenu(nullptr)
        , m_pSearchBox(nullptr)
        , m_pTable(nullptr)
        , m_pFavoritesTable(nullptr)
        , m_pStackedLayout(nullptr)
        , m_nLocalMarketType(tkq::TKSD_EQUITY)
        , m_filterCategory(0)
        , m_nFutureVarietyIndex(-1)
        , m_pRefreshTimer(nullptr)
        , m_bDataDirty(false)
    {
        createUi();

        // 自选列表变更时刷新自选表格
        tkd::CWatchlistManager::instance()->connectChanged([this]() {
            populateFavoritesList();
        });

        // 初始加载数据 (沪A) + 填充自选表格
        populateStockList();
        populateFavoritesList();

        // 订阅价格变更 — 按当前分类过滤 (沪A)
        subscribeStockPriceChanges();

        // 合约列表变更时刷新 (初始异步加载完成/交易日切换重载后), marshal 到 UI 线程
        QPointer<CQuoteCompactListPanel> pInstrThis(this);
        m_instrumentsConn = tkd::CInstrumentCenter::instance()->connectInstrumentsChanged([pInstrThis]() {
            if (!pInstrThis)
                return;
            QMetaObject::invokeMethod(pInstrThis, [pInstrThis]() {
                if (pInstrThis)
                    pInstrThis->populateStockList();
            }, Qt::QueuedConnection);
        });

        // 期货合约列表变更时刷新 (期货模式下生效, populateStockList 内部按市场类型分支)
        m_futureInstrConn = tkd::CInstrumentCenter::instance()->connectFutureInstrumentsChanged([pInstrThis]() {
            if (!pInstrThis)
                return;
            QMetaObject::invokeMethod(pInstrThis, [pInstrThis]() {
                if (pInstrThis)
                    pInstrThis->populateStockList();
            }, Qt::QueuedConnection);
        });

        // 3秒统一刷新定时器: 价格回调只更新数据不重绘, 定时器统一刷新
        m_pRefreshTimer = new QTimer(this);
        m_pRefreshTimer->setInterval(3000);
        m_pRefreshTimer->setSingleShot(false);
        connect(m_pRefreshTimer, &QTimer::timeout, this, &CQuoteCompactListPanel::onPriceTick);
    }

    CQuoteCompactListPanel::~CQuoteCompactListPanel()
    {
        // 断开所有信号连接, 防止回调在对象销毁后触发崩溃
        m_priceConn.disconnect();
        m_favPriceConn.disconnect();
        m_instrumentsConn.disconnect();
        m_futureInstrConn.disconnect();
    }

    void CQuoteCompactListPanel::showEvent(QShowEvent* e)
    {
        // 变为可见时标记脏数据触发一次刷新 (不可见期间回调被跳过)
        m_bDataDirty = true;
        if (m_pRefreshTimer && !m_pRefreshTimer->isActive())
            m_pRefreshTimer->start();
        tkb::IDockableWidget::showEvent(e);
    }

    void CQuoteCompactListPanel::onPriceTick()
    {
        // 1秒统一刷新: 有脏数据时重绘
        if (m_bDataDirty)
        {
            m_bDataDirty = false;
            if (m_pTable)
                m_pTable->update();
            if (m_pFavoritesTable)
                m_pFavoritesTable->update();
        }
        else
        {
            // 无数据变化, 停止定时器 (下次回调会重新启动)
            if (m_pRefreshTimer)
                m_pRefreshTimer->stop();
        }
    }

    void CQuoteCompactListPanel::subscribeStockPriceChanges()
    {
        m_priceConn.disconnect();
        QPointer<CQuoteCompactListPanel> pThis(this);

        // 期货模式: 订阅期货价格 (独立的价格存储)
        if (m_nLocalMarketType == tkq::TKSD_FUTURE)  // 期货
        {
            m_priceConn = tkd::CQuotePriceCenter::instance()->connectFuturePriceChanged(
                [pThis](const std::vector<tks::CFutureInstrumentPricePtr>& prices) {
                    if (!pThis)
                        return;
                    std::vector<tks::CFutureInstrumentPricePtr> pricesCopy = prices;
                    QMetaObject::invokeMethod(pThis, [pThis, pricesCopy]() {
                        if (!pThis || !pThis->isVisible() || !pThis->m_pModel)
                            return;
                        bool bUpdated = false;
                        for (size_t i = 0; i < pricesCopy.size(); ++i)
                        {
                            const tks::CFutureInstrumentPricePtr& ptrPrice = pricesCopy[i];
                            if (!ptrPrice)
                                continue;
                            r_uint64 uKey = tkq::stockHash(ptrPrice->m_stock.m_strExchangeID, ptrPrice->m_stock.m_strInstrumentID);
                            auto it = pThis->m_rowIndexByStockHash.find(uKey);
                            if (it == pThis->m_rowIndexByStockHash.end())
                                continue;
                            tkb::IBaseTableDataQtr qData = pThis->m_pModel->getDataByIndex(it.value());
                            CHpfCompactData* pData = dynamic_cast<CHpfCompactData*>(qData.data());
                            if (pData)
                            {
                                pData->m_dLastPrice = ptrPrice->m_dLastPrice;
                                pData->m_dUpDownRate = ptrPrice->m_dUpDownRate;
                                bUpdated = true;
                            }
                        }
                        if (bUpdated)
                        {
                            pThis->m_bDataDirty = true;
                            if (pThis->m_pRefreshTimer && !pThis->m_pRefreshTimer->isActive())
                                pThis->m_pRefreshTimer->start();
                        }
                    }, Qt::QueuedConnection);
                });
            return;
        }

        // 股票/期权模式: bUseAll 时使用 ALL 过滤器, 否则按分类订阅
        bool bUseAll = (m_nLocalMarketType != tkq::TKSD_EQUITY) || (m_filterCategory == 0);

        if (bUseAll)
        {
            m_priceConn = tkd::CQuotePriceCenter::instance()->connectPriceChanged(
                [pThis](const std::vector<tks::CStockInstrumentPricePtr>& prices) {
                    if (!pThis)
                        return;
                    std::vector<tks::CStockInstrumentPricePtr> pricesCopy = prices;
                    QMetaObject::invokeMethod(pThis, [pThis, pricesCopy]() {
                        if (!pThis || !pThis->isVisible() || !pThis->m_pModel)
                            return;
                        bool bUpdated = false;
                        for (size_t i = 0; i < pricesCopy.size(); ++i)
                        {
                            const tks::CStockInstrumentPricePtr& ptrPrice = pricesCopy[i];
                            if (!ptrPrice)
                                continue;
                            r_uint64 uKey = tkq::stockHash(ptrPrice->m_stock.m_strExchangeID, ptrPrice->m_stock.m_strInstrumentID);
                            auto it = pThis->m_rowIndexByStockHash.find(uKey);
                            if (it == pThis->m_rowIndexByStockHash.end())
                                continue;
                            tkb::IBaseTableDataQtr qData = pThis->m_pModel->getDataByIndex(it.value());
                            CHpfCompactData* pData = dynamic_cast<CHpfCompactData*>(qData.data());
                            if (pData)
                            {
                                pData->m_dLastPrice = ptrPrice->m_dLastPrice;
                                pData->m_dUpDownRate = ptrPrice->m_dUpDownRate;
                                bUpdated = true;
                            }
                        }
                        if (bUpdated)
                        {
                            pThis->m_bDataDirty = true;
                            if (pThis->m_pRefreshTimer && !pThis->m_pRefreshTimer->isActive())
                                pThis->m_pRefreshTimer->start();
                        }
                    }, Qt::QueuedConnection);
                });
        }
        else
        {
            m_priceConn = tkd::CQuotePriceCenter::instance()->connectPriceChanged(
                m_filterCategory,
                [pThis](const std::vector<tks::CStockInstrumentPricePtr>& prices) {
                    if (!pThis)
                        return;
                    // 价格回调运行在网络线程, 必须 marshal 到 UI 线程操作控件
                    std::vector<tks::CStockInstrumentPricePtr> pricesCopy = prices;
                    QMetaObject::invokeMethod(pThis, [pThis, pricesCopy]() {
                        if (!pThis || !pThis->isVisible() || !pThis->m_pModel)
                            return;
                        bool bUpdated = false;
                        for (size_t i = 0; i < pricesCopy.size(); ++i)
                        {
                            const tks::CStockInstrumentPricePtr& ptrPrice = pricesCopy[i];
                            if (!ptrPrice)
                                continue;
                            r_uint64 uKey = tkq::stockHash(ptrPrice->m_stock.m_strExchangeID, ptrPrice->m_stock.m_strInstrumentID);
                            auto it = pThis->m_rowIndexByStockHash.find(uKey);
                            if (it == pThis->m_rowIndexByStockHash.end())
                                continue;
                            tkb::IBaseTableDataQtr qData = pThis->m_pModel->getDataByIndex(it.value());
                            CHpfCompactData* pData = dynamic_cast<CHpfCompactData*>(qData.data());
                            if (pData)
                            {
                                pData->m_dLastPrice = ptrPrice->m_dLastPrice;
                                pData->m_dUpDownRate = ptrPrice->m_dUpDownRate;
                                bUpdated = true;
                            }
                        }
                        // 标记脏数据 + 启动3秒定时器, 不直接 update()
                        if (bUpdated)
                        {
                            pThis->m_bDataDirty = true;
                            if (pThis->m_pRefreshTimer && !pThis->m_pRefreshTimer->isActive())
                                pThis->m_pRefreshTimer->start();
                        }
                    }, Qt::QueuedConnection);
                });
        }
    }

    bool CQuoteCompactListPanel::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        if (nEventID == tkb::EVT_PUSH_BUTTON_CLICKED)
        {
            // tab 切换: 合约 / 自选
            if (nSenderID == ID_TAB_CONTRACTS && m_pStackedLayout)
            {
                m_pStackedLayout->setCurrentIndex(0);
                return true;
            }
            if (nSenderID == ID_TAB_FAVORITES && m_pStackedLayout)
            {
                m_pStackedLayout->setCurrentIndex(1);
                populateFavoritesList();
                return true;
            }
        }

        // 搜索框文本变化
        if (nEventID == tkb::EVT_LINEEDIT_TEXT_CHANGED && nSenderID == ID_SEARCH_BOX)
        {
            m_strSearchText = qsParam.trimmed();
            populateStockList();
            return true;
        }

        // 表格行双击 → 切换到 K线详情
        if (nEventID == tkb::EVT_TABLE_ROW_DOUBLE_CLICKED)
        {
            r_int32 nRowIndex = static_cast<r_int32>(uIntParam);
            tkb::IBaseTableDataQtr qData;
            if (m_pModel)
                qData = m_pModel->getDataByIndex(nRowIndex);
            if (!qData && m_pFavModel)
                qData = m_pFavModel->getDataByIndex(nRowIndex);

            if (qData)
            {
                CHpfCompactData* pCompactData = dynamic_cast<CHpfCompactData*>(qData.data());
                if (pCompactData)
                {
                    deliverEvent(tkb::EVT_QUOTE_SNAPSHOT_TRUN_DETAIL, -1, pCompactData->m_uKey);
                    return true;
                }
            }
        }

        return tkb::IDockableWidget::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    void CQuoteCompactListPanel::createUi()
    {
        tkb::CWidget* pContainer = new tkb::CWidget("compact_list_container", this);

        tkb::CWidgetList* pMainLayout = new tkb::CWidgetList(Qt::Vertical, pContainer);
        pMainLayout->setMargin(0, 0, 0, 0);
        pMainLayout->setSpacing(0);

        // — tab bar —
        tkb::CWidgetList* pTabBar = new tkb::CWidgetList(Qt::Horizontal, pContainer);
        pTabBar->setFixedHeight(36);
        pTabBar->setMargin(8, 0, 0, 0);  // 左侧不贴边
        pTabBar->setSpacing(0);
        pTabBar->setBackgroundColor(tkb::CLR_Quote_Strip);

        m_pBtnContracts = new CUnderlineTabButton(ID_TAB_CONTRACTS, pTabBar);
        m_pBtnContracts->setText(QStringLiteral("合约"));
        m_pBtnContracts->setCheckable(true);
        m_pBtnContracts->setAutoExclusive(true);
        m_pBtnContracts->setChecked(true);
        pTabBar->addFixedWidget(m_pBtnContracts, tkb::WAC_MIDDLE);

        m_pBtnFavorites = new CUnderlineTabButton(ID_TAB_FAVORITES, pTabBar);
        m_pBtnFavorites->setText(QStringLiteral("自选"));
        m_pBtnFavorites->setCheckable(true);
        m_pBtnFavorites->setAutoExclusive(true);
        pTabBar->addFixedWidget(m_pBtnFavorites, tkb::WAC_MIDDLE);

        pTabBar->addStretchSpace(1);

        // 右对齐菜单按钮 (用原生 QToolButton 避免 CToolButton 事件拦截)
        m_pBtnMenu = new QToolButton(pTabBar);
        m_pBtnMenu->setText(QStringLiteral("≡"));
        m_pBtnMenu->setAutoRaise(true);
        m_pBtnMenu->setToolButtonStyle(Qt::ToolButtonTextOnly);
        m_pBtnMenu->setFixedSize(28, 36);
        m_pBtnMenu->setStyleSheet(QStringLiteral(
            "QToolButton { background: transparent; border: none; color: #9AA3B5; font-size: 16px; }"
            "QToolButton:hover { color: #60A5FA; }"
        ));
        QObject::connect(m_pBtnMenu, &QToolButton::clicked, this, [this]() {
            QMenu menu(m_pBtnMenu);

            QAction* pActClear = menu.addAction(QStringLiteral("清空自选"));
            menu.addSeparator();
            QAction* pActRefresh = menu.addAction(QStringLiteral("刷新自选列表"));

            QObject::connect(pActClear, &QAction::triggered, this, [this]() {
                tkd::CWatchlistManager::instance()->clear();
            });
            QObject::connect(pActRefresh, &QAction::triggered, this, [this]() {
                populateFavoritesList();
            });

            menu.exec(m_pBtnMenu->mapToGlobal(QPoint(m_pBtnMenu->width(), m_pBtnMenu->height())));
        });
        pTabBar->addFixedWidget(m_pBtnMenu, tkb::WAC_MIDDLE);

        // — 搜索框（带边距容器）—
        tkb::CWidget* pSearchWrap = new tkb::CWidget("search_wrap", pContainer);
        pSearchWrap->setBackgroundColor(tkb::CLR_Quote_Strip);
        pSearchWrap->setFixedHeight(40);
        m_pSearchBox = new tkb::CLineEdit(ID_SEARCH_BOX, pSearchWrap);
        m_pSearchBox->setPlaceholderText(QStringLiteral("搜索代码/名称..."));
        m_pSearchBox->setFixedHeight(28);
        m_pSearchBox->setFont(TK_FNT(tkb::FNT_QuoteTier));
        m_pSearchBox->setStyleSheet(QStringLiteral(
            "QLineEdit {"
            "  background: #0B0F17;"
            "  color: #F8FAFC;"
            "  border: 1px solid #283448;"
            "  border-radius: 4px;"
            "  padding: 2px 8px;"
            "}"
            "QLineEdit:focus { border: 1px solid #60A5FA; }"
        ));
        pSearchWrap->setInnerStretchWidget(m_pSearchBox, 8, 6, 8, 6);

        // — stacked content（两个 HPF 表格）—
        tkb::CWidget* pStackHost = new tkb::CWidget("compact_stack_host", pContainer);
        pStackHost->setBackgroundColor(tkb::CLR_Quote_Canvas);
        m_pStackedLayout = new tkb::CStackedWidget(pStackHost);

        // 合约表格
        QSharedPointer<CHpfCompactModel> pModel = QSharedPointer<CHpfCompactModel>::create();
        CHpfCompactTable* pTable = new CHpfCompactTable(1, m_pStackedLayout);
        pTable->setCompactModel(pModel);
        m_pModel = pModel;
        m_pTable = pTable;
        m_pStackedLayout->addWidget(m_pTable);

        // 自选表格
        QSharedPointer<CHpfCompactModel> pFavModel = QSharedPointer<CHpfCompactModel>::create();
        CHpfCompactTable* pFavTable = new CHpfCompactTable(2, m_pStackedLayout);
        pFavTable->setCompactModel(pFavModel);
        m_pFavModel = pFavModel;
        m_pFavoritesTable = pFavTable;
        m_pStackedLayout->addWidget(m_pFavoritesTable);

        m_pStackedLayout->setCurrentIndex(0);

        pStackHost->setInnerStretchWidget(m_pStackedLayout);

        // 布局：tab bar → 搜索框 → 表格 (底部菜单栏已移出到 CQuotePanelManager)
        pMainLayout->addFixedWidget(pTabBar, tkb::WAC_FILL);
        pMainLayout->addFixedWidget(pSearchWrap, tkb::WAC_FILL);
        pMainLayout->addStretchWidget(pStackHost, 1, tkb::WAC_FILL);

        // 初始分类过滤: 沪A
        {
            tkq::SecurityType t;
            t.setMajorKind(tkq::SecurityType::MAJOR_KIND_STOCK);
            t.setMarket(tkq::SecurityType::MARKET_SH);
            t.setBoard(tkq::SecurityType::BOARD_ZHU_BAN_A);
            m_filterCategory = t.value();
        }

        pContainer->setInnerStretchWidget(pMainLayout);

        setWidget(pContainer, tkb::IDockableWidget::Insert_NoScroll);
    }

    void CQuoteCompactListPanel::setLocalMarketType(r_int32 nType)
    {
        m_nLocalMarketType = nType;
        if (nType != 1)
            m_strFutureExchange.clear();
        populateStockList();
        subscribeStockPriceChanges();
    }

    void CQuoteCompactListPanel::setFutureMarketFilter(const QString& exchange, r_int32 nVarietyIndex)
    {
        m_strFutureExchange = exchange;
        m_nFutureVarietyIndex = nVarietyIndex;
        if (m_nLocalMarketType == tkq::TKSD_FUTURE)
        {
            populateStockList();
            subscribeStockPriceChanges();
            if (m_pTable)
            {
                CHpfCompactTable* pCompactTable = static_cast<CHpfCompactTable*>(m_pTable);
                pCompactTable->adjustColumnWidthOnInit();
                pCompactTable->update();
            }
        }
    }

    void CQuoteCompactListPanel::setCompactCategoryFilter(tkq::TKSecuClass cat)
    {
        m_filterCategory = cat;
        subscribeStockPriceChanges();
        populateStockList();
        if (m_pTable)
        {
            CHpfCompactTable* pCompactTable = static_cast<CHpfCompactTable*>(m_pTable);
            pCompactTable->adjustColumnWidthOnInit();
            pCompactTable->update();
        }
    }

    void CQuoteCompactListPanel::populateStockList()
    {
        if (!m_pModel)
            return;

        // 按市场类型分支: 期货/期权走独立填充逻辑
        if (m_nLocalMarketType == tkq::TKSD_FUTURE)  // 期货
        {
            populateFutureList();
            return;
        }
        if (m_nLocalMarketType == tkq::TKSD_OPTION)  // 期权
        {
            populateOptionList();
            return;
        }

        // 股票模式: 按分类标签过滤

        tkd::CInstrumentCenter* pCenter = tkd::CInstrumentCenter::instance();
        if (!pCenter)
            return;

        // 用预分桶索引直接取匹配分类的合约, 无需遍历全部
        boost::shared_ptr<const std::vector<tks::CStockInstrumentDetailPtr> > instruments =
            pCenter->getInstrumentsByCategory(m_filterCategory);
        if (!instruments || instruments->empty())
            return;

        QList<tkb::IBaseTableDataQtr> datas;
        datas.reserve(static_cast<r_int32>(instruments->size()));
        r_int32 nCount = 0;
        for (size_t i = 0; i < instruments->size(); ++i)
        {
            const tks::CStockInstrumentDetailPtr& ptrIns = (*instruments)[i];
            if (!ptrIns)
                continue;

            // ETF 标签下仅显示 ETF (基金大类中二次过滤)
            tkq::SecurityType stFilter(m_filterCategory);
            if (stFilter.majorKind() == tkq::SecurityType::MAJOR_KIND_FUND &&
                stFilter.market() == 0 && stFilter.board() == 0)
            {
                if (!tkq::isETF(ptrIns->m_stock.m_uSecurityID))
                    continue;
            }
            // 可转债标签下仅显示可转债 (债券大类中二次过滤)
            if (stFilter.majorKind() == tkq::SecurityType::MAJOR_KIND_BOND &&
                stFilter.market() == 0 && stFilter.board() == 0)
            {
                if (!tkq::isConvBond(ptrIns->m_stock.m_uSecurityID))
                    continue;
            }

            // 搜索框过滤 (按代码/名称)
            if (!m_strSearchText.isEmpty())
            {
                QString qsCode = tkb::sToQs(ptrIns->m_stock.m_strInstrumentID);
                QString qsName = tkb::sToQs(ptrIns->m_stock.m_strInstrumentName);
                if (!qsCode.contains(m_strSearchText, Qt::CaseInsensitive) &&
                    !qsName.contains(m_strSearchText, Qt::CaseInsensitive))
                    continue;
            }

            r_uint64 uKey = tkq::stockHash(ptrIns->m_stock.m_strExchangeID, ptrIns->m_stock.m_strInstrumentID);
            tks::CStockInstrumentPricePtr ptrPrice = tkd::CQuotePriceCenter::instance()->getPrice(uKey);
            double dUpDownRate = 0.0;
            double dLastPrice = 0.0;
            if (ptrPrice)
            {
                dUpDownRate = ptrPrice->m_dUpDownRate;
                dLastPrice = ptrPrice->m_dLastPrice;
            }

            QSharedPointer<CHpfCompactData> qData = QSharedPointer<CHpfCompactData>::create();
            qData->m_qsCode = tkb::sToQs(ptrIns->m_stock.m_strInstrumentID);
            qData->m_qsName = tkb::sToQs(ptrIns->m_stock.m_strInstrumentName);
            qData->m_uKey = uKey;
            qData->m_dLastPrice = dLastPrice;
            qData->m_dUpDownRate = dUpDownRate;
            qData->m_nAddSeq = nCount;

            datas.append(qData);
            ++nCount;
        }

        // 批量替换 (reloadData 内部排序一次, 替代逐个 updateData 的 O(n²))
        m_pModel->reloadData(datas);

        // 构建 stockHash → 行号索引 (价格回调直接定位, 避免 sToQs)
        m_rowIndexByStockHash.clear();
        for (r_int32 i = 0; i < m_pModel->rowCount(); ++i)
        {
            tkb::IBaseTableDataQtr qData = m_pModel->getDataByIndex(i);
            CHpfCompactData* pData = dynamic_cast<CHpfCompactData*>(qData.data());
            if (!pData) continue;
            m_rowIndexByStockHash[pData->m_uKey] = i;
        }

        if (m_pTable)
        {
            m_pTable->update();
        }
    }

    void CQuoteCompactListPanel::populateFutureList()
    {
        if (!m_pModel)
            return;

        tkd::CInstrumentCenter* pCenter = tkd::CInstrumentCenter::instance();
        if (!pCenter)
            return;

        // 期货合约独立存储 (含期货+期货期权: IF/IFO/SF/SFO/DF/DFO/ZF/INE/GF)
        boost::shared_ptr<const unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr> > futures =
            pCenter->getFutureInstruments();

        QList<tkb::IBaseTableDataQtr> datas;
        r_int32 nCount = 0;

        // ── 先尝试从真实数据加载 (按交易所过滤) ──
        if (futures && !futures->empty())
        {
            datas.reserve(static_cast<r_int32>(futures->size()));
            unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr>::const_iterator it;
            for (it = futures->begin(); it != futures->end(); ++it)
            {
                const tks::CFutureInstrumentDetailPtr& ptrIns = it->second;
                if (!ptrIns)
                    continue;

                // 按交易所过滤
                if (!m_strFutureExchange.isEmpty())
                {
                    QString qsExch = tkb::sToQs(ptrIns->m_stock.m_strExchangeID);
                    if (qsExch != m_strFutureExchange)
                        continue;
                }

                // 搜索框过滤 (按代码/名称)
                if (!m_strSearchText.isEmpty())
                {
                    QString qsCode = tkb::sToQs(ptrIns->m_stock.m_strInstrumentID);
                    QString qsName = tkb::sToQs(ptrIns->m_stock.m_strInstrumentName);
                    if (!qsCode.contains(m_strSearchText, Qt::CaseInsensitive) &&
                        !qsName.contains(m_strSearchText, Qt::CaseInsensitive))
                        continue;
                }

                r_uint64 uKey = tkq::stockHash(ptrIns->m_stock.m_strExchangeID, ptrIns->m_stock.m_strInstrumentID);
                tks::CFutureInstrumentPricePtr ptrFutPrice = tkd::CQuotePriceCenter::instance()->getFuturePrice(uKey);
                double dUpDownRate = 0.0;
                double dLastPrice = 0.0;
                if (ptrFutPrice)
                {
                    dUpDownRate = ptrFutPrice->m_dUpDownRate;
                    dLastPrice = ptrFutPrice->m_dLastPrice;
                }

                QSharedPointer<CHpfCompactData> qData = QSharedPointer<CHpfCompactData>::create();
                qData->m_qsCode = tkb::sToQs(ptrIns->m_stock.m_strInstrumentID);
                qData->m_qsName = tkb::sToQs(ptrIns->m_stock.m_strInstrumentName);
                qData->m_uKey = uKey;
                qData->m_dLastPrice = dLastPrice;
                qData->m_dUpDownRate = dUpDownRate;
                qData->m_nAddSeq = nCount;

                datas.append(qData);
                ++nCount;
            }
        }

        // ── 如果无真实数据, 生成假数据 (按交易所) ──
        if (datas.isEmpty() && !m_strFutureExchange.isEmpty())
        {
            struct FakeVar { const char* code; const char* name; double basePrice; };
            static const FakeVar s_cffex[] = {
                {"IF","沪深300",3850.0},{"IH","上证50",2580.0},{"IC","中证500",5420.0},
                {"IM","中证1000",6120.0},{"T","十年国债",101.25},{"TF","五年国债",102.38},{"TS","二年国债",101.52}};
            static const FakeVar s_shfe[] = {
                {"CU","铜",68500.0},{"AL","铝",19850.0},{"ZN","锌",21200.0},{"PB","铅",16750.0},
                {"NI","镍",138200.0},{"SN","锡",225800.0},{"AU","黄金",512.80},{"AG","白银",7385.0},
                {"RB","螺纹钢",3685.0},{"HC","热轧卷板",3920.0},{"SS","不锈钢",13850.0},
                {"FU","燃料油",3280.0},{"BU","沥青",3725.0},{"RU","橡胶",14280.0},{"SP","纸浆",5680.0}};
            static const FakeVar s_dce[] = {
                {"A","豆一",4520.0},{"M","豆粕",3185.0},{"Y","豆油",8250.0},{"P","棕榈油",7280.0},
                {"C","玉米",2485.0},{"CS","玉米淀粉",2980.0},{"JD","鸡蛋",3580.0},
                {"L","塑料",8250.0},{"V","PVC",5820.0},{"PP","聚丙烯",7580.0},
                {"J","焦炭",2580.0},{"JM","焦煤",1380.0},{"I","铁矿石",865.0},
                {"EG","乙二醇",4580.0},{"EB","苯乙烯",8520.0},{"PG","液化气",4680.0}};
            static const FakeVar s_czce[] = {
                {"SR","白糖",6280.0},{"CF","棉花",14850.0},{"TA","PTA",5850.0},{"MA","甲醇",2580.0},
                {"OI","菜油",8650.0},{"RM","菜粕",2780.0},{"SF","硅铁",6850.0},{"SM","锰硅",6420.0},
                {"FG","玻璃",1580.0},{"AP","苹果",7850.0},{"CJ","红枣",9850.0},{"UR","尿素",2120.0},
                {"SA","纯碱",1850.0},{"PF","短纤",7250.0},{"SH","烧碱",2680.0}};
            static const FakeVar s_ine[] = {
                {"SC","原油",625.0},{"LU","低硫燃油",3850.0},{"BC","国际铜",68200.0},
                {"NR","20号胶",11250.0},{"EU","欧线集运",2150.0}};
            static const FakeVar s_gfex[] = {
                {"SI","工业硅",12850.0},{"LC","碳酸锂",88500.0}};

            struct VarSet { const FakeVar* items; r_int32 count; };
            VarSet vs = {nullptr, 0};
            if (m_strFutureExchange == "IF")  vs = {s_cffex, (r_int32)(sizeof(s_cffex)/sizeof(s_cffex[0]))};
            else if (m_strFutureExchange == "SF")  vs = {s_shfe,  (r_int32)(sizeof(s_shfe)/sizeof(s_shfe[0]))};
            else if (m_strFutureExchange == "DF")  vs = {s_dce,   (r_int32)(sizeof(s_dce)/sizeof(s_dce[0]))};
            else if (m_strFutureExchange == "ZF")  vs = {s_czce,  (r_int32)(sizeof(s_czce)/sizeof(s_czce[0]))};
            else if (m_strFutureExchange == "INE") vs = {s_ine,   (r_int32)(sizeof(s_ine)/sizeof(s_ine[0]))};
            else if (m_strFutureExchange == "GF")  vs = {s_gfex,  (r_int32)(sizeof(s_gfex)/sizeof(s_gfex[0]))};

            if (vs.items)
            {
                QRandomGenerator rng(QTime::currentTime().msec());
                static const char* s_months[] = {"2501", "2502", "2503", "2504", "2505", "2506"};

                // 品种过滤: m_nFutureVarietyIndex >= 0 时只显示该品种
                r_int32 nVarStart = (m_nFutureVarietyIndex >= 0 && m_nFutureVarietyIndex < vs.count) ? m_nFutureVarietyIndex : 0;
                r_int32 nVarEnd   = (m_nFutureVarietyIndex >= 0 && m_nFutureVarietyIndex < vs.count) ? m_nFutureVarietyIndex + 1 : vs.count;

                for (r_int32 v = nVarStart; v < nVarEnd; ++v)
                {
                    for (r_int32 m = 0; m < 6; ++m)
                    {
                        if (m >= 3 && (v % 3 != 0)) break;

                        QString qsCode = QString::fromLatin1(vs.items[v].code) + QString::fromLatin1(s_months[m]);
                        QString qsName = QString::fromUtf8(vs.items[v].name) + QStringLiteral(" ") + QString::fromLatin1(s_months[m]);

                        double dRate = (rng.bounded(1000) - 500) / 100.0;
                        double dLastPrice = vs.items[v].basePrice * (1.0 + dRate / 100.0);

                        r_uint64 uKey = tkq::stockHash(m_strFutureExchange.toStdString(), qsCode.toStdString());

                        QSharedPointer<CHpfCompactData> qData = QSharedPointer<CHpfCompactData>::create();
                        qData->m_qsCode = qsCode;
                        qData->m_qsName = qsName;
                        qData->m_uKey = uKey;
                        qData->m_dLastPrice = dLastPrice;
                        qData->m_dUpDownRate = dRate;
                        qData->m_nAddSeq = nCount;

                        datas.append(qData);
                        ++nCount;
                    }
                }
            }
        }

        if (datas.isEmpty())
        {
            m_pModel->reloadData(datas);
            if (m_pTable)
                m_pTable->update();
            return;
        }

        m_pModel->reloadData(datas);

        // 构建 stockHash → 行号索引
        m_rowIndexByStockHash.clear();
        for (r_int32 i = 0; i < m_pModel->rowCount(); ++i)
        {
            tkb::IBaseTableDataQtr qData = m_pModel->getDataByIndex(i);
            CHpfCompactData* pData = dynamic_cast<CHpfCompactData*>(qData.data());
            if (!pData) continue;
            m_rowIndexByStockHash[pData->m_uKey] = i;
        }

        if (m_pTable)
            m_pTable->update();
    }

    void CQuoteCompactListPanel::populateOptionList()
    {
        if (!m_pModel)
            return;

        tkd::CInstrumentCenter* pCenter = tkd::CInstrumentCenter::instance();
        if (!pCenter)
            return;

        // 股票期权 (SHO/SZO) 在股票合约列表中, 按 exchangeID 过滤
        boost::shared_ptr<const std::vector<tks::CStockInstrumentDetailPtr> > instruments =
            pCenter->getInstrumentsByCategory(0);  // 全部
        if (!instruments || instruments->empty())
        {
            QList<tkb::IBaseTableDataQtr> emptyDatas;
            m_pModel->reloadData(emptyDatas);
            if (m_pTable)
                m_pTable->update();
            return;
        }

        QList<tkb::IBaseTableDataQtr> datas;
        r_int32 nCount = 0;
        for (size_t i = 0; i < instruments->size(); ++i)
        {
            const tks::CStockInstrumentDetailPtr& ptrIns = (*instruments)[i];
            if (!ptrIns)
                continue;

            // 仅显示股票期权 (SHO/SZO)
            if (!isStockOptionMarket(ptrIns->m_stock.m_strExchangeID))
                continue;

            // 搜索框过滤 (按代码/名称)
            if (!m_strSearchText.isEmpty())
            {
                QString qsCode = tkb::sToQs(ptrIns->m_stock.m_strInstrumentID);
                QString qsName = tkb::sToQs(ptrIns->m_stock.m_strInstrumentName);
                if (!qsCode.contains(m_strSearchText, Qt::CaseInsensitive) &&
                    !qsName.contains(m_strSearchText, Qt::CaseInsensitive))
                    continue;
            }

            r_uint64 uKey = tkq::stockHash(ptrIns->m_stock.m_strExchangeID, ptrIns->m_stock.m_strInstrumentID);
            tks::CStockInstrumentPricePtr ptrPrice = tkd::CQuotePriceCenter::instance()->getPrice(uKey);
            double dUpDownRate = 0.0;
            double dLastPrice = 0.0;
            if (ptrPrice)
            {
                dUpDownRate = ptrPrice->m_dUpDownRate;
                dLastPrice = ptrPrice->m_dLastPrice;
            }

            QSharedPointer<CHpfCompactData> qData = QSharedPointer<CHpfCompactData>::create();
            qData->m_qsCode = tkb::sToQs(ptrIns->m_stock.m_strInstrumentID);
            qData->m_qsName = tkb::sToQs(ptrIns->m_stock.m_strInstrumentName);
            qData->m_uKey = uKey;
            qData->m_dLastPrice = dLastPrice;
            qData->m_dUpDownRate = dUpDownRate;
            qData->m_nAddSeq = nCount;

            datas.append(qData);
            ++nCount;
        }

        m_pModel->reloadData(datas);

        // 构建 stockHash → 行号索引
        m_rowIndexByStockHash.clear();
        for (r_int32 i = 0; i < m_pModel->rowCount(); ++i)
        {
            tkb::IBaseTableDataQtr qData = m_pModel->getDataByIndex(i);
            CHpfCompactData* pData = dynamic_cast<CHpfCompactData*>(qData.data());
            if (!pData) continue;
            m_rowIndexByStockHash[pData->m_uKey] = i;
        }

        if (m_pTable)
            m_pTable->update();
    }

    void CQuoteCompactListPanel::populateFavoritesList()
    {
        if (!m_pFavModel)
            return;

        // 清空旧数据
        m_pFavModel->clearData();

        tkd::CWatchlistManager* pWatchMgr = tkd::CWatchlistManager::instance();
        if (!pWatchMgr)
            return;

        std::vector<r_uint64> watchlist = pWatchMgr->getWatchlist();
        if (watchlist.empty())
        {
            m_favPriceConn.disconnect();
            m_favRowIndexByStockHash.clear();
            if (m_pFavoritesTable)
                m_pFavoritesTable->update();
            return;
        }

        tkd::CInstrumentCenter* pCenter = tkd::CInstrumentCenter::instance();
        if (!pCenter)
            return;

        r_int32 nCount = 0;
        for (r_uint64 uKey : watchlist)
        {
            tks::CStockInstrumentDetailPtr ptrIns = pCenter->getInstrument(uKey);
            if (!ptrIns)
                continue;

            tks::CStockInstrumentPricePtr ptrPrice = tkd::CQuotePriceCenter::instance()->getPrice(uKey);
            double dUpDownRate = 0.0;
            double dLastPrice = 0.0;
            if (ptrPrice)
            {
                dUpDownRate = ptrPrice->m_dUpDownRate;
                dLastPrice = ptrPrice->m_dLastPrice;
            }

            QSharedPointer<CHpfCompactData> qData = QSharedPointer<CHpfCompactData>::create();
            qData->m_qsCode = tkb::sToQs(ptrIns->m_stock.m_strInstrumentID);
            qData->m_qsName = tkb::sToQs(ptrIns->m_stock.m_strInstrumentName);
            qData->m_uKey = uKey;
            qData->m_dLastPrice = dLastPrice;
            qData->m_dUpDownRate = dUpDownRate;
            qData->m_nAddSeq = nCount;

            m_pFavModel->updateData(qData);
            ++nCount;
        }

        // 构建 stockHash → 行号索引 (价格回调直接定位, 避免 sToQs)
        m_favRowIndexByStockHash.clear();
        for (r_int32 i = 0; i < m_pFavModel->rowCount(); ++i)
        {
            tkb::IBaseTableDataQtr qData = m_pFavModel->getDataByIndex(i);
            CHpfCompactData* pData = dynamic_cast<CHpfCompactData*>(qData.data());
            if (!pData) continue;
            m_favRowIndexByStockHash[pData->m_uKey] = i;
        }

        if (m_pFavoritesTable)
        {
            m_pFavoritesTable->update();
        }

        // 退订旧自选价格, 按新自选列表重新订阅
        m_favPriceConn.disconnect();
        m_favPriceConn = tkd::CQuotePriceCenter::instance()->connectPriceChanged(
            watchlist,
            [this](const std::vector<tks::CStockInstrumentPricePtr>& prices) {
                // 价格回调运行在网络线程, 必须 marshal 到 UI 线程操作控件
                std::vector<tks::CStockInstrumentPricePtr> pricesCopy = prices;
                QMetaObject::invokeMethod(this, [this, pricesCopy]() {
                    if (!isVisible() || !m_pFavModel)
                        return;
                    bool bUpdated = false;
                    for (size_t i = 0; i < pricesCopy.size(); ++i)
                    {
                        const tks::CStockInstrumentPricePtr& ptrPrice = pricesCopy[i];
                        if (!ptrPrice)
                            continue;
                        r_uint64 uKey = tkq::stockHash(ptrPrice->m_stock.m_strExchangeID, ptrPrice->m_stock.m_strInstrumentID);
                        auto it = m_favRowIndexByStockHash.find(uKey);
                        if (it == m_favRowIndexByStockHash.end())
                            continue;
                        tkb::IBaseTableDataQtr qData = m_pFavModel->getDataByIndex(it.value());
                        CHpfCompactData* pData = dynamic_cast<CHpfCompactData*>(qData.data());
                        if (pData)
                        {
                            pData->m_dLastPrice = ptrPrice->m_dLastPrice;
                            pData->m_dUpDownRate = ptrPrice->m_dUpDownRate;
                            bUpdated = true;
                        }
                    }
                    if (bUpdated)
                    {
                        m_bDataDirty = true;
                        if (m_pRefreshTimer && !m_pRefreshTimer->isActive())
                            m_pRefreshTimer->start();
                    }
                }, Qt::QueuedConnection);
            });
    }

}
