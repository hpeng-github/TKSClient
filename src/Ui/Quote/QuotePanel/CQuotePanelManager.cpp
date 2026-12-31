#include "CQuotePanelManager.h"
#include "CQuoteStockListPanel.h"
#include "CQuoteChartPanel.h"
#include <QWidget/BaseWidget/CStackedWidget.h>
#include <UiResource/CThemeManager.h>
#include <UiResource/CThemeDef.h>
#include <UiEvent/eventDef.h>
#include <utils/Func/commonID.h>
#include <utils/Log/CLogCenter.h>

namespace tkc
{
    CQuotePanelManager::CQuotePanelManager(QWidget* parent /*= nullptr*/)
        : tkc::IBasePanelManager(parent)
        , m_pStackedWidget(nullptr)
        , m_pStockListPanel(nullptr)
        , m_pChartPanel(nullptr)
        , m_pCenterArea(nullptr)
        , m_bDetailMode(false)
        , m_bStockListCreated(false)
        , m_nSourceMenuID(-1)
    {
        createUi();
        setBackgroundColor(tkb::CLR_WIDGET_Quote);
    }

    CQuotePanelManager::~CQuotePanelManager()
    {
    }

    void CQuotePanelManager::showDetail(r_uint64 uKey, const std::string& strMarket)
    {
        enterDetailMode(uKey, strMarket);
    }

    void CQuotePanelManager::switchToMainList()
    {
        if (m_bDetailMode) exitDetailMode();
        ensureStockListPanel();
    }

    void CQuotePanelManager::switchToWatchlist()
    {
        if (m_bDetailMode) exitDetailMode();
        ensureStockListPanel();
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
        {
            m_bDetailMode = false;
            if (m_pChartPanel)
                m_pChartPanel->exitChartMode();

            if (m_nSourceMenuID > 0 && m_nSourceMenuID != tkb::G_ID_QUOTE)
            {
                // 从 AI 等非行情面板进入的, ESC 返回来源面板
                deliverEvent(tkb::EVT_NAVIGATION_BTN_CLICKED, m_nSourceMenuID, 0, QString(), nullptr);
                m_nSourceMenuID = -1;
            }
            else
            {
                // 从行情面板进入的, ESC 返回合约列表 (page0)
                ensureStockListPanel();
                if (m_pStackedWidget && m_pStockListPanel)
                    m_pStackedWidget->setCurrentWidget(m_pStockListPanel);
            }
        }
    }

    void CQuotePanelManager::createUi()
    {
        // 只创建空的 stackedWidget, page0 (主合约列表) 延迟到首次需要时才创建
        m_pStackedWidget = new tkb::CStackedWidget(this);
        // 放一个轻量占位 widget 到 index 0, 确保 stackedWidget 初始不为空
        // (空的 stackedWidget 在 dock area 中首次布局时尺寸为 0, 后续 addWidget 的控件不会正确显示)
        m_pStackedWidget->addWidget(new QWidget());
        m_pCenterArea = setCentralWidget(m_pStackedWidget);
    }

    void CQuotePanelManager::ensureStockListPanel()
    {
        if (m_bStockListCreated)
            return;

        m_bStockListCreated = true;
        m_pStockListPanel = new CQuoteStockListPanel(this);

        // 删除占位 widget, 把真正的 stockListPanel 插到 index 0
        QWidget* pPlaceholder = m_pStackedWidget->widget(0);
        m_pStackedWidget->insertWidget(0, m_pStockListPanel);
        if (pPlaceholder)
        {
            m_pStackedWidget->removeWidget(pPlaceholder);
            pPlaceholder->deleteLater();
        }

        // 如果当前不在详情模式, 切到 page0
        if (!m_bDetailMode)
            m_pStackedWidget->setCurrentIndex(0);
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

        // 主列表页未创建时 (搜索框直进详情), 根据合约类型设默认简表分类
        if (nMarketIndex < 0 && !m_bDetailMode)
            nMarketIndex = MARKET_DROPDOWN_STOCK;

        // 先创建内容 (enterChartMode 内部调 ensureDetailPage), 再切页 (避免白屏)
        if (m_pChartPanel)
            m_pChartPanel->enterChartMode(uKey, strMarket, nMarketIndex);

        // 切到图表面板 (index 不固定: page0 未创建时 chartPanel 在 index 0, 已创建时在 index 1)
        if (m_pStackedWidget && m_pChartPanel)
        {
            // 找到 chartPanel 在 stackedWidget 中的 index
            r_int32 nIdx = -1;
            for (r_int32 i = 0; i < m_pStackedWidget->count(); ++i)
            {
                if (m_pStackedWidget->widget(i) == m_pChartPanel)
                {
                    nIdx = i;
                    break;
                }
            }
            if (nIdx >= 0)
                m_pStackedWidget->setCurrentIndex(nIdx);
        }
        m_bDetailMode = true;
    }

    void CQuotePanelManager::exitDetailMode()
    {
        if (!m_bDetailMode)
            return;

        ensureStockListPanel();

        if (m_pStackedWidget && m_pStockListPanel)
            m_pStackedWidget->setCurrentWidget(m_pStockListPanel);

        if (m_pChartPanel)
            m_pChartPanel->exitChartMode();

        m_bDetailMode = false;
    }

}
