/*
 *  行情面板 - 主合约列表（报价列表 + 底部分类菜单栏）
 *  @since：  2026-11-30
 *  @notices：
 *     - 从原 CQuoteStockListPanel 简化，去掉内部 StackWidget 和详情页
 *     - 与 CQuoteChartPanel 同级，由 CQuotePanelManager 的 StackWidget 管理
 *     - 底部分类栏: 市场下拉(单选) + 所有股票 + 沪A/深A/创业板/科创板/可转债/指数 + 所有ETF + 自选股
 */

#ifndef __TKC_UI_QUOTE_CQUOTESTOCKLISTPANEL_H__
#define __TKC_UI_QUOTE_CQUOTESTOCKLISTPANEL_H__

#include <QWidget/DockWidget/IDockableWidget.h>
#include <QWidget/BaseWidget/CWidgetList.h>
#include <quoter/SecurityCategory.h>
#include <QMap>
#include <QPair>

namespace tkb
{
    class CFilterTabBar;
}

class QToolButton;

namespace tkc
{
    class CQuoteSnapshotWidget;

    // 市场下拉单选索引 (底部栏市场下拉: 股票/期货/期权)
    enum EMarketDropdown
    {
        MARKET_DROPDOWN_STOCK  = 0,  // 股票
        MARKET_DROPDOWN_FUTURE = 1,  // 期货
        MARKET_DROPDOWN_OPTION = 2,  // 期权
    };

    // 分类标签按钮 ID — 6位分层编码 MMXXPP (菜单/市场/品种)
    //   10xxxx = 股票层: 100100=沪A, 100200=深A, ...
    //   20xxxx = 期货层: 200000=全部, 200100=中金所, 200101=IF, 200201=CU, ...
    //   900001 = 自选 (不归层)
    enum ECategoryTabID
    {
        // 股票层 (10xxxx)
        ID_TAB_SH_A       = 100100,
        ID_TAB_SZ_A       = 100200,
        ID_TAB_CHUANGYE   = 100300,
        ID_TAB_KECHUANG   = 100400,
        ID_TAB_BOND       = 100500,
        ID_TAB_INDEX      = 100600,
        ID_TAB_WATCHLIST  = 900001,  // 自选股（不归层）

        // 期货层 (20xxxx)
        ID_VARIETY_ALL_FUTURE = 200000,  // 品种行"全部期货"
        ID_VARIETY_ALL_OPTION = 200001,  // 品种行"全部期权"
        ID_VARIETY_SPREAD     = 200002,  // 品种行"套利合约"
        ID_TAB_FUTURE_CFFEX = 200100,  // 中金所
        ID_TAB_FUTURE_SHFE  = 200200,  // 上期所
        ID_TAB_FUTURE_DCE   = 200300,  // 大商所
        ID_TAB_FUTURE_CZCE  = 200400,  // 郑商所
        ID_TAB_FUTURE_INE   = 200500,  // 能源中心
        ID_TAB_FUTURE_GFEX  = 200600,  // 广期所
        ID_VARIETY_SPREAD_BASE = 200700, // 套利品种标签起始 (200700+xx)
    };

    class DLL_TRANS_QUOTEPANEL CQuoteStockListPanel : public tkb::IDockableWidget
    {
    public:
        CQuoteStockListPanel(QWidget* parent = nullptr);
        virtual ~CQuoteStockListPanel();

        void setCategoryFilter(tkq::TKSecuClass id);
        void setWatchlistMode(bool bWatchlist);
        /// 获取当前市场下拉索引 (0=股票 1=期货 2=期权)
        r_int32 getMarketDropdownIndex() const;

    protected:
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;

        void createUi();

    private:
        tkb::CFilterTabBar* createCategoryBar();
        void ensureFutureTabsCreated();   // 懒创建期货品种 tab (首次切期货时调用)
        void applySingleTabFilter(r_int32 nTabIndex);
        void onMarketDropdownChanged(r_int32 nIndex);
        void applyFutureMarketFilter(r_int32 nTabIndex);
        void setMarketDropdownIndex(r_int32 nIndex);

        CQuoteSnapshotWidget*                   m_pSnapshotWidget;
        tkb::CWidgetList*                       m_pContainer;
        tkb::CFilterTabBar*                     m_pCategoryBar;
        QToolButton*                            m_pMktBtn;
        tkq::TKSecuClass                        m_singleTabFilters[8];
        r_int32                                 m_nSingleTabCount;
        QMap<r_int32, QPair<QString,r_int32> >    m_varietyTabMap;
        QMap<r_int32, QPair<QString,QString> >    m_spreadTabMap;  // tabID → (exchange, varietyCode)
        QString                                 m_strCurrentExchange;
        bool                                    m_bOptionMode = false;  // 期权模式 (市场下拉选"期权"时为true)
        bool                                    m_bFutureTabsCreated = false;  // 期货品种 tab 是否已创建
    };
} // namespace tkc
#endif // __TKC_UI_QUOTE_CQUOTESTOCKLISTPANEL_H__
