#include "CQuoteCompactListPanel.h"
#include <DataCenter/CInstrumentCenter.h>
#include <DataCenter/CQuotePriceCenter.h>
#include <DataCenter/CWatchlistManager.h>
#include <Client/ClientManager/CClientManager.h>
#include <Quote/tks_QuoteStructs.h>
#include <quoter/SecurityCategory.h>
#include <quoter/SecurityClassifier.h>
#include <quoter/QuoteFunc.h>
#include <quoter/QuoteMeta.h>
#include <utils/Func/commonFunc.h>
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
#include <QWidget/BaseTable/CHpfTableBody.h>
#include <QWidget/BaseTable/Delegate/IBaseTableDelegate.h>
#include <QWidget/BaseTable/Delegate/CDualLineDelegate.h>
#include <QWidget/BaseTable/CTableStruct.h>
#include <QWidget/BaseTable/CTableDef.h>
#include <UiEvent/eventDef.h>
#include <QtWidgets/QPushButton>
#include <QPointer>

// tab 按钮ID
enum CompactTabID
{
    ID_TAB_CONTRACTS = 1,
    ID_TAB_FAVORITES = 2,
    ID_SEARCH_BOX    = 3,
};

// 表格ID
enum CompactTableID
{
    ID_TABLE_CONTRACTS = 1,   // 合约表格
    ID_TABLE_FAVORITES = 2,   // 自选表格
};

// 精简表格列定义 — 3列布局 (代码+名称 / 最新价 / 涨跌+涨幅)
enum ECompactColumn
{
    IDC_Compact_Info = 0,    // 代码 + 名称 (两行)
    IDC_Compact_Price,       // 最新价 (单行)
    IDC_Compact_Change,      // 涨跌 + 涨幅 (两行)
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
    string                  m_strMarket;   // 市场代码 (事件传递用, 避免底层反查)
    double                  m_dLastPrice;
    double                  m_dUpDown;
    double                  m_dUpDownRate;
    r_int32                     m_nPriceDecimals = 2;  // 价格小数位 (由 priceDecimals() 计算)

    QString key() override
    {
        return m_qsCode;
    }

    QString getDisplayQString(r_int32 nColID) const override
    {
        switch (nColID)
        {
        case IDC_Compact_Info:
            // 名称与代码相同时只显示一行 (期权/套利场景)
            return (m_qsName.isEmpty() || m_qsName == m_qsCode) ? m_qsCode : (m_qsCode + QStringLiteral("\n") + m_qsName);
        case IDC_Compact_Price:
            return (!tku::isInvalidValue(m_dLastPrice) && m_dLastPrice > 0)
                ? QString::number(m_dLastPrice, 'f', m_nPriceDecimals) : QStringLiteral("--");
        case IDC_Compact_Change:
            {
                if (tku::isInvalidValue(m_dUpDown) || tku::isInvalidValue(m_dUpDownRate))
                    return QStringLiteral("--\n--");
                QString qsUpDown = QString("%1%2").arg(m_dUpDown >= 0 ? "+" : "").arg(m_dUpDown, 0, 'f', m_nPriceDecimals);
                QString qsRate = QString("%1%2%").arg(m_dUpDownRate >= 0 ? "+" : "").arg(m_dUpDownRate, 0, 'f', 2);
                return qsUpDown + QStringLiteral("\n") + qsRate;
            }
        default: return QString();
        }
    }

    tkb::EThemeColor getTextColor(r_int32 nColID) const override
    {
        switch (nColID)
        {
        case IDC_Compact_Info:
            return tkb::CLR_Quote_InstrName;
        case IDC_Compact_Price:
        case IDC_Compact_Change:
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
        case IDC_Compact_Info:
            return tkb::ALN_LEFT | tkb::ALN_VCENTER;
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
        case IDC_Compact_Info:   return QStringLiteral("合约");
        case IDC_Compact_Price:  return QStringLiteral("最新");
        case IDC_Compact_Change: return QStringLiteral("涨跌");
        default: return QString();
        }
    }

    QVariant::Type columnType(r_int32 nColID) const override
    {
        return QVariant::String;
    }

    tkb::EThemeFont columnFont(r_int32 nColID) const override
    {
        return tkb::FNT_QuoteTableContent;
    }

    r_int32 rowHeight() const override { return 48; }  // 两行: 代码+名称 / 涨跌+涨幅, 留足间距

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
        tkb::ETableFlags flags = tkb::TF_HPF_COMMON)
        : tkb::CHpfTable(nID, parent, flags)
    {
        setBackgroundColor(tkb::CLR_Quote_Canvas);
        setPartBackgroundColor(tkb::IBaseTable::TP_HEADER, tkb::CLR_Quote_Strip);
        setPartBackgroundColor(tkb::IBaseTable::TP_BODY, tkb::CLR_Quote_Canvas);
        if (m_pBodyWidgetList)
            m_pBodyWidgetList->setBackgroundColor(tkb::CLR_Quote_Canvas);
    }

    // 固定列宽: 最新价=90, 涨跌=85, 合约=剩余
    void adjustColumnWidth() override
    {
        updateColumnWidth(IDC_Compact_Price, 90);
        updateColumnWidth(IDC_Compact_Change, 85);
        r_int32 nInfoW = width() - 90 - 85 - 20;  // 留 20px 给垂直滚动条
        if (nInfoW < 80) nInfoW = 80;
        updateColumnWidth(IDC_Compact_Info, nInfoW);
        applyColumnLayout();
    }

    void setCompactModel(QSharedPointer<CHpfCompactModel> pModel)
    {
        setTableModel(pModel);
        if (m_body)
        {
            // 列0: 代码(蓝色,居中) + 名称(合约名色,居中)
            QSharedPointer<tkb::CDualLineDelegate> pInfoDel = QSharedPointer<tkb::CDualLineDelegate>::create(0, m_body);
            pInfoDel->setLineColor(0, tkb::CLR_PrimaryNormal);
            pInfoDel->setLineColor(1, tkb::CLR_Quote_InstrName);
            pInfoDel->setLineAlign(0, tkb::ALN_HCENTER | tkb::ALN_VCENTER);
            pInfoDel->setLineAlign(1, tkb::ALN_HCENTER | tkb::ALN_VCENTER);
            if (tkb::CHpfTableBodyColumn* pCol = m_body->getColumnByIndex(0))
                pCol->setDelegate(pInfoDel);

            // 列2: 涨跌(动态色,右对齐) + 涨幅(动态色,右对齐)
            QSharedPointer<tkb::CDualLineDelegate> pChangeDel = QSharedPointer<tkb::CDualLineDelegate>::create(2, m_body);
            pChangeDel->setLineUseDataColor(0, true);
            pChangeDel->setLineUseDataColor(1, true);
            pChangeDel->setLineAlign(0, tkb::ALN_RIGHT | tkb::ALN_VCENTER);
            pChangeDel->setLineAlign(1, tkb::ALN_RIGHT | tkb::ALN_VCENTER);
            if (tkb::CHpfTableBodyColumn* pCol = m_body->getColumnByIndex(2))
                pCol->setDelegate(pChangeDel);
        }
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
        if (m_nLocalMarketType == 1)  // 1=期货 (MARKET_DROPDOWN_FUTURE, 非 TKSD_FUTURE=2)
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
                                pData->m_dUpDown = ptrPrice->m_dUpDown;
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
                                pData->m_dUpDown = ptrPrice->m_dUpDown;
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
                                pData->m_dUpDown = ptrPrice->m_dUpDown;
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
        // nSenderID: 1=合约表格, 2=自选表格
        if (nEventID == tkb::EVT_TABLE_ROW_DOUBLE_CLICKED)
        {
            r_int32 nRowIndex = static_cast<r_int32>(uIntParam);
            tkb::IBaseTableDataQtr qData;
            if (nSenderID == ID_TABLE_FAVORITES && m_pFavModel)
                qData = m_pFavModel->getDataByIndex(nRowIndex);
            else if (m_pModel)
                qData = m_pModel->getDataByIndex(nRowIndex);

            if (qData)
            {
                CHpfCompactData* pCompactData = dynamic_cast<CHpfCompactData*>(qData.data());
                if (pCompactData)
                {
                    deliverEvent(tkb::EVT_QUOTE_SNAPSHOT_TRUN_DETAIL, -1, pCompactData->m_uKey,
                        QString::fromStdString(pCompactData->m_strMarket));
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
        CHpfCompactTable* pTable = new CHpfCompactTable(ID_TABLE_CONTRACTS, m_pStackedLayout);
        pTable->setCompactModel(pModel);
        m_pModel = pModel;
        m_pTable = pTable;
        m_pStackedLayout->addWidget(m_pTable);

        // 自选表格
        QSharedPointer<CHpfCompactModel> pFavModel = QSharedPointer<CHpfCompactModel>::create();
        CHpfCompactTable* pFavTable = new CHpfCompactTable(ID_TABLE_FAVORITES, m_pStackedLayout);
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
            t.setMinorKind(tkq::SecurityType::STOCK_MAIN_A);
            m_filterCategory = t.value();
        }

        pContainer->setInnerStretchWidget(pMainLayout);

        setWidget(pContainer, tkb::IDockableWidget::Insert_NoScroll);
    }

    void CQuoteCompactListPanel::setLocalMarketType(r_int32 nType)
    {
        m_nLocalMarketType = nType;
        if (nType != 1)  // 1=期货 (MARKET_DROPDOWN_FUTURE), 非期货时填充股票列表
        {
            m_strFutureExchange.clear();
            populateStockList();
            subscribeStockPriceChanges();
        }
        // 期货模式: 延迟到 setFutureMarketFilter 时再填充, 避免双重 populate
    }

    void CQuoteCompactListPanel::setFutureMarketFilter(const QString& exchange, r_int32 nFilterType,
                                                        const QString& qsFilterCode)
    {
        m_strFutureExchange = exchange;
        m_nFutureVarietyIndex = nFilterType;
        m_strFilterCode = qsFilterCode;
        if (m_nLocalMarketType == 1)  // 1=期货 (MARKET_DROPDOWN_FUTURE, 非 TKSD_FUTURE=2)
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
        if (m_nLocalMarketType == 1)  // 1=期货 (MARKET_DROPDOWN_FUTURE, 非 TKSD_FUTURE=2)
        {
            populateFutureList();
            return;
        }
        if (m_nLocalMarketType == 2)  // 2=期权 (MARKET_DROPDOWN_OPTION)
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

            // ETF 标签下仅显示 ETF
            tkq::SecurityType stFilter(m_filterCategory);
            if (stFilter.majorKind() == tkq::SecurityType::MAJOR_KIND_ETF &&
                stFilter.market() == 0 && stFilter.minorKind() == 0)
            {
                if (!tkq::isETF(ptrIns->m_stock.m_uSecurityID))
                    continue;
            }
            // 可转债标签下仅显示可转债 (债券大类中二次过滤)
            if (stFilter.majorKind() == tkq::SecurityType::MAJOR_KIND_BOND &&
                stFilter.market() == 0 && stFilter.minorKind() == 0)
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
            double dUpDown = 0.0;
            if (ptrPrice)
            {
                dUpDownRate = ptrPrice->m_dUpDownRate;
                dLastPrice = ptrPrice->m_dLastPrice;
                dUpDown = ptrPrice->m_dUpDown;
            }

            QSharedPointer<CHpfCompactData> qData = QSharedPointer<CHpfCompactData>::create();
            qData->m_qsCode = tkb::sToQs(ptrIns->m_stock.m_strInstrumentID);
            qData->m_qsName = tkb::sToQs(ptrIns->m_stock.m_strInstrumentName);
            qData->m_uKey = uKey;
            qData->m_strMarket = ptrIns->m_stock.m_strExchangeID;
            qData->m_dLastPrice = dLastPrice;
            qData->m_dUpDown = dUpDown;
            qData->m_dUpDownRate = dUpDownRate;
            qData->m_nPriceDecimals = priceDecimals(ptrIns->m_stock.m_uSecurityID);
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

        // 期货合约独立存储 (含期货+期货期权+套利: IF/IFO/IPS 等)
        // 按交易所预分桶获取, 避免遍历全部交易所合约
        boost::shared_ptr<const std::vector<tks::CFutureInstrumentDetailPtr> > futures;
        if (!m_strFutureExchange.isEmpty())
            futures = pCenter->getFutureInstrumentsByExchange(m_strFutureExchange.toStdString());

        QList<tkb::IBaseTableDataQtr> datas;
        r_int32 nCount = 0;

        // 品种代码前缀匹配 (下一个字符必须是数字, 避免 "A" 匹配 "AL"; 大小写不敏感: SHFE合约码为小写)
        std::function<bool(const QString&, const QString&)> matchVariety =
            [](const QString& qsCode, const QString& qsPrefix) -> bool {
            if (!qsCode.startsWith(qsPrefix, Qt::CaseInsensitive))
                return false;
            r_int32 nLen = qsPrefix.length();
            if (nLen >= qsCode.length())
                return true;
            return qsCode.at(nLen).isDigit();
        };

        // ── 按过滤类型筛选 ──
        // m_nFutureVarietyIndex: FVF_ALL=-1, FVF_FUTURE=-2, FVF_FUTURE_OPTION=-3, FVF_SPREAD=-4, >=0=品种代码
        r_int32 nFilter = m_nFutureVarietyIndex;

        if (futures && !futures->empty())
        {
            datas.reserve(static_cast<r_int32>(futures->size()));
            for (const tks::CFutureInstrumentDetailPtr& ptrIns : *futures)
            {
                if (!ptrIns)
                    continue;

                tkq::TKSecuClass secuID = ptrIns->m_stock.m_uSecurityID;
                QString qsInstCode = tkb::sToQs(ptrIns->m_stock.m_strInstrumentID);

                // 按过滤类型筛选
                if (nFilter == FVF_FUTURE)        // 仅期货 (可带品种码)
                {
                    if (!tkq::isFutureNormal(secuID))
                        continue;
                    if (!m_strFilterCode.isEmpty())
                    {
                        const char* pVarCode = tkq::futureVarietyCodeById(secuID);
                        if (!pVarCode || QString::fromLatin1(pVarCode).compare(m_strFilterCode, Qt::CaseInsensitive) != 0)
                            continue;
                    }
                }
                else if (nFilter == FVF_FUTURE_OPTION)  // 仅期货期权 (可带品种码)
                {
                    if (!tkq::isFutureOption(secuID))
                        continue;
                    if (!m_strFilterCode.isEmpty())
                    {
                        const char* pVarCode = tkq::futureVarietyCodeById(secuID);
                        if (!pVarCode || QString::fromLatin1(pVarCode).compare(m_strFilterCode, Qt::CaseInsensitive) != 0)
                            continue;
                    }
                }
                else if (nFilter == FVF_SPREAD)   // 仅套利合约
                {
                    if (!tkq::isFutureSpread(secuID))
                        continue;
                    // 套利品种代码过滤 (如 "IPS CF&CY")
                    if (!m_strFilterCode.isEmpty())
                    {
                        QString qsVarCode = tkb::sToQs(ptrIns->m_strVarietyCode);
                        if (qsVarCode != m_strFilterCode)
                            continue;
                    }
                }
                // FVF_ALL (-1): 不过滤, 全部显示

                // 搜索框过滤 (按代码/名称)
                if (!m_strSearchText.isEmpty())
                {
                    QString qsName = tkb::sToQs(ptrIns->m_stock.m_strInstrumentName);
                    if (!qsInstCode.contains(m_strSearchText, Qt::CaseInsensitive) &&
                        !qsName.contains(m_strSearchText, Qt::CaseInsensitive))
                        continue;
                }

                r_uint64 uKey = tkq::stockHash(ptrIns->m_stock.m_strExchangeID, ptrIns->m_stock.m_strInstrumentID);
                tks::CFutureInstrumentPricePtr ptrFutPrice = tkd::CQuotePriceCenter::instance()->getFuturePrice(uKey);
                double dUpDownRate = 0.0;
                double dLastPrice = 0.0;
                double dUpDown = 0.0;
                if (ptrFutPrice)
                {
                    dUpDownRate = ptrFutPrice->m_dUpDownRate;
                    dLastPrice = ptrFutPrice->m_dLastPrice;
                    dUpDown = ptrFutPrice->m_dUpDown;
                }

                QSharedPointer<CHpfCompactData> qData = QSharedPointer<CHpfCompactData>::create();
                qData->m_qsCode = tkb::sToQs(ptrIns->m_stock.m_strInstrumentID);
                qData->m_qsName = tkb::sToQs(ptrIns->m_stock.m_strInstrumentName);
                qData->m_uKey = uKey;
                qData->m_strMarket = ptrIns->m_stock.m_strExchangeID;
                qData->m_dLastPrice = dLastPrice;
                qData->m_dUpDown = dUpDown;
                qData->m_dUpDownRate = dUpDownRate;
                qData->m_nAddSeq = nCount;

                datas.append(qData);
                ++nCount;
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
            double dUpDown = 0.0;
            if (ptrPrice)
            {
                dUpDownRate = ptrPrice->m_dUpDownRate;
                dLastPrice = ptrPrice->m_dLastPrice;
                dUpDown = ptrPrice->m_dUpDown;
            }

            QSharedPointer<CHpfCompactData> qData = QSharedPointer<CHpfCompactData>::create();
            qData->m_qsCode = tkb::sToQs(ptrIns->m_stock.m_strInstrumentID);
            qData->m_qsName = tkb::sToQs(ptrIns->m_stock.m_strInstrumentName);
            qData->m_uKey = uKey;
            qData->m_strMarket = ptrIns->m_stock.m_strExchangeID;
            qData->m_dLastPrice = dLastPrice;
            qData->m_dUpDown = dUpDown;
            qData->m_dUpDownRate = dUpDownRate;
            qData->m_nPriceDecimals = priceDecimals(ptrIns->m_stock.m_uSecurityID);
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
            double dUpDown = 0.0;
            if (ptrPrice)
            {
                dUpDownRate = ptrPrice->m_dUpDownRate;
                dLastPrice = ptrPrice->m_dLastPrice;
                dUpDown = ptrPrice->m_dUpDown;
            }

            QSharedPointer<CHpfCompactData> qData = QSharedPointer<CHpfCompactData>::create();
            qData->m_qsCode = tkb::sToQs(ptrIns->m_stock.m_strInstrumentID);
            qData->m_qsName = tkb::sToQs(ptrIns->m_stock.m_strInstrumentName);
            qData->m_uKey = uKey;
            qData->m_strMarket = ptrIns->m_stock.m_strExchangeID;
            qData->m_dLastPrice = dLastPrice;
            qData->m_dUpDown = dUpDown;
            qData->m_dUpDownRate = dUpDownRate;
            qData->m_nPriceDecimals = priceDecimals(ptrIns->m_stock.m_uSecurityID);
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
                            pData->m_dUpDown = ptrPrice->m_dUpDown;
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
