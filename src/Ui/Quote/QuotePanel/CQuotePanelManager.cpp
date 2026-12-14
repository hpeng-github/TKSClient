#include "CQuotePanelManager.h"
#include "CQuoteStockListPanel.h"
#include "CQuoteChartPanel.h"
#include <QWidget/BaseWidget/CStackedWidget.h>
#include <UiResource/CThemeManager.h>
#include <UiResource/CThemeDef.h>

namespace tkc
{
    CQuotePanelManager::CQuotePanelManager(QWidget* parent /*= nullptr*/)
        : tkc::IBasePanelManager(parent)
        , m_pStackedWidget(nullptr)
        , m_pStockListPanel(nullptr)
        , m_pChartPanel(nullptr)
        , m_pCenterArea(nullptr)
        , m_bDetailMode(false)
    {
        createUi();
        setBackgroundColor(tkb::CLR_WIDGET_Quote);
    }

    CQuotePanelManager::~CQuotePanelManager()
    {
    }

    void CQuotePanelManager::showDetail(r_uint64 uKey)
    {
        enterDetailMode(uKey, "");  // 搜索对话框仅查股票, market 为空时走股票分支
    }

    void CQuotePanelManager::switchToMainList()
    {
        if (m_bDetailMode) exitDetailMode();
    }

    void CQuotePanelManager::switchToWatchlist()
    {
        if (m_bDetailMode) exitDetailMode();
        if (m_pStockListPanel)
            m_pStockListPanel->setWatchlistMode(true);
    }

    bool CQuotePanelManager::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        switch (nEventID)
        {
        case tkb::EVT_QUOTE_SNAPSHOT_TRUN_DETAIL:
            enterDetailMode(uIntParam, qsParam.toStdString());
            return true;
        default:
            break;
        }
        return tkc::IBasePanelManager::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    bool CQuotePanelManager::handleButtonClicked(r_int32 nSenderID, r_int32 uIntParam, QString qsParam, void* pParam)
    {
        return true;
    }

    void CQuotePanelManager::keyPressEvent(QKeyEvent* e)
    {
        tkc::IBasePanelManager::keyPressEvent(e);
        if (e->key() == Qt::Key_Escape && m_bDetailMode)
            exitDetailMode();
    }

    void CQuotePanelManager::createUi()
    {
        m_pStockListPanel = new CQuoteStockListPanel(this);

        m_pStackedWidget = new tkb::CStackedWidget(this);
        m_pStackedWidget->addWidget(m_pStockListPanel);   // page0 — 主合约列表
        m_pStackedWidget->setCurrentIndex(0);

        // page1 (CQuoteChartPanel) 延迟创建, 首次进入详情模式时才构造
        m_pCenterArea = setCentralWidget(m_pStackedWidget);
    }

    void CQuotePanelManager::enterDetailMode(r_uint64 uKey, const std::string& strMarket)
    {
        // 延迟创建图表面板 (首次进入详情模式时才构造)
        if (!m_pChartPanel)
        {
            m_pChartPanel = new CQuoteChartPanel(this);
            if (m_pStackedWidget)
                m_pStackedWidget->addWidget(m_pChartPanel);
        }

        // 已在详情模式时, 不重置简表菜单 (保留用户当前选中的分类)
        r_int32 nMarketIndex = -1;
        if (!m_bDetailMode && m_pStockListPanel)
            nMarketIndex = m_pStockListPanel->getMarketDropdownIndex();

        if (m_pChartPanel)
            m_pChartPanel->enterChartMode(uKey, strMarket, nMarketIndex);

        if (m_pStackedWidget)
            m_pStackedWidget->setCurrentIndex(1);

        m_bDetailMode = true;
    }

    void CQuotePanelManager::exitDetailMode()
    {
        if (!m_bDetailMode)
            return;

        if (m_pStackedWidget)
            m_pStackedWidget->setCurrentIndex(0);

        if (m_pChartPanel)
            m_pChartPanel->exitChartMode();

        m_bDetailMode = false;
    }

}
