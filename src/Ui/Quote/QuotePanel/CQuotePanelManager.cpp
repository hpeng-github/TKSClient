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
        enterDetailMode(uKey);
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
            enterDetailMode(uIntParam);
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
        m_pChartPanel = new CQuoteChartPanel(this);

        m_pStackedWidget = new tkb::CStackedWidget(this);
        m_pStackedWidget->addWidget(m_pStockListPanel);   // page0 — 主合约列表
        m_pStackedWidget->addWidget(m_pChartPanel);       // page1 — K线详情
        m_pStackedWidget->setCurrentIndex(0);

        m_pCenterArea = setCentralWidget(m_pStackedWidget);
    }

    void CQuotePanelManager::enterDetailMode(r_uint64 uKey)
    {
        if (m_pChartPanel)
            m_pChartPanel->enterChartMode(uKey);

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
