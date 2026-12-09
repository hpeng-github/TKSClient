/*
 *  行情面板 - K线详情页（简表 + K线 + 关联合约 + 盘口 + 底部简表菜单栏）
 *  @since：  2026-11-30
 *  @notices：
 *     - 从 CQuoteStockListPanel 的 ensureDetailPage 提取为独立面板
 *     - 与 CQuoteStockListPanel 同级，由 CQuotePanelManager 的 StackWidget 管理
 *     - 底部简表菜单栏: 与 CQuoteStockListPanel 一致 (除自选股外)
 */

#ifndef __TKC_UI_QUOTE_CQUOTECHARTPANEL_H__
#define __TKC_UI_QUOTE_CQUOTECHARTPANEL_H__

#include <QWidget/DockWidget/IDockableWidget.h>
#include <QWidget/BaseWidget/CWidgetList.h>
#include <quoter/SecurityCategory.h>
#include "CHpfFutureListTable.h"
#include <QMap>
#include <QPair>

namespace tkb
{
    class CKLineMainWidget;
    class CFilterTabBar;
    class CWidget;
}

class QToolButton;

namespace tkc
{
    class CQuoteCompactListPanel;
    class CQuoteRelatedListPanel;
    class CQuoteOrderBookPanel;

    // 简表分类标签按钮 ID — 6位分层编码 MMXXPP (同 CQuoteStockListPanel, 除自选股外)
    enum ECompactTabID
    {
        // 股票层 (10xxxx)
        ID_COMPACT_SH_A       = 100100,
        ID_COMPACT_SZ_A       = 100200,
        ID_COMPACT_CHUANGYE   = 100300,
        ID_COMPACT_KECHUANG   = 100400,
        ID_COMPACT_BOND       = 100500,
        ID_COMPACT_INDEX      = 100600,

        // 期货层 (20xxxx)
        ID_COMPACT_VARIETY_ALL_FUTURE  = 200000,
        ID_COMPACT_VARIETY_ALL_OPTION  = 200001,
        ID_COMPACT_VARIETY_SPREAD      = 200002,
        ID_COMPACT_FUTURE_CFFEX = 200100,
        ID_COMPACT_FUTURE_SHFE  = 200200,
        ID_COMPACT_FUTURE_DCE   = 200300,
        ID_COMPACT_FUTURE_CZCE  = 200400,
        ID_COMPACT_FUTURE_INE   = 200500,
        ID_COMPACT_FUTURE_GFEX  = 200600,
        ID_COMPACT_VARIETY_SPREAD_BASE = 200700,
    };

    class DLL_TRANS_QUOTEPANEL CQuoteChartPanel : public tkb::IDockableWidget
    {
    public:
        CQuoteChartPanel(QWidget* parent = nullptr);
        virtual ~CQuoteChartPanel();

        /// 进入K线详情模式: 设置合约数据给各子面板
        void enterChartMode(r_uint64 uKey, const std::string& strMarket, r_int32 nMarketDropdownIndex = 0);
        /// 退出K线详情模式
        void exitChartMode();

        /// 获取内部精简列表面板
        CQuoteCompactListPanel* compactListPanel() { return m_pCompactListPanel; }

    protected:
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;

        void createUi();

    private:
        void ensureDetailPage();
        tkb::CFilterTabBar* createCompactListBar();
        void applyCompactTabFilter(r_int32 nTabIndex);
        void onCompactMarketChanged(r_int32 nIndex);
        void setCompactMarketIndex(r_int32 nIndex);
        void selectCompactExchange(const std::string& strExchange);

        // 详情页子组件
        bool                                m_bDetailPageCreated;
        tkb::CWidget*                       m_pDetailHolder;
        tkb::CKLineMainWidget*              m_pKLineWidget;
        CQuoteCompactListPanel*             m_pCompactListPanel;
        CQuoteRelatedListPanel*             m_pRelatedListPanel;
        CQuoteOrderBookPanel*               m_pOrderBookPanel;
        r_uint64                            m_uPrevTimeShareKey;
        std::string                         m_strPrevMarket;   // 退订上一个合约分时所需的市场代码
        std::string                         m_strPrevCode;     // 退订上一个合约分时所需的合约代码

        // 底部简表菜单栏 (双排: 品种行 + 市场行, 同一个 CFilterTabBar)
        tkb::CWidgetList*                      m_pContainer;
        tkb::CFilterTabBar*                    m_pCompactListBar;
        QToolButton*                           m_pCompactMktBtn;
        tkq::TKSecuClass                       m_compactTabFilters[8];
        r_int32                                m_nCompactTabCount;
        QMap<r_int32, QPair<QString,QString> > m_compactVarietyTabMap;  // tabID → (exchange, varietyCode) 期货品种
        QMap<r_int32, QPair<QString,QString> > m_compactOptionVarietyTabMap;  // tabID → (exchange, varietyCode) 期权品种
        QMap<r_int32, QPair<QString,QString> > m_compactSpreadTabMap;  // tabID → (exchange, varietyCode)
        QString                                m_strCompactExchange;
        bool                                   m_bOptionMode = false;  // 期权模式 (品种行"全部期权")
    };
} // namespace tkc
#endif // __TKC_UI_QUOTE_CQUOTECHARTPANEL_H__
