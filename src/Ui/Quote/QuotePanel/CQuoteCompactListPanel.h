/*
 *  行情面板 - 左侧精简合约列表 + 自选股
 *  @since：  2026-11-12
 */

#ifndef __TKC_UI_QUOTE_CQUOTECOMPACTLISTPANEL_H__
#define __TKC_UI_QUOTE_CQUOTECOMPACTLISTPANEL_H__

#include <QWidget/DockWidget/IDockableWidget.h>
#include <quoter/SecurityCategory.h>
#include "CHpfFutureListTable.h"
#include <boost/signals2.hpp>

namespace tkb
{
    class CToolButton;
    class CStackedWidget;
    class CHpfTable;
    class CHpfTableModel;
    class CFilterTabBar;
    class CLineEdit;
}



namespace tkc
{
    class DLL_TRANS_QUOTEPANEL CQuoteCompactListPanel : public tkb::IDockableWidget
    {
    public:
        CQuoteCompactListPanel(QWidget* parent = nullptr);
        virtual ~CQuoteCompactListPanel();

        void populateStockList();
        void populateFavoritesList();

        // 异步填充股票列表: 数据组装在 POOL_DATA 线程池执行, 完成后 marshal 回 UI 线程 reloadData
        void populateStockListAsync();

        // ── 外部控制接口 (菜单栏移出到 CQuotePanelManager) ──
        void setLocalMarketType(r_int32 nType);                 // 0=股票 1=期货 2=期权
        void setCompactCategoryFilter(tkq::TKSecuClass cat); // 设置分类过滤并刷新
        void setFutureMarketFilter(const QString& exchange, r_int32 nFilterType = FVF_ALL,
                                   const QString& qsFilterCode = QString()); // 期货模式: 按交易所+过滤类型/品种代码过滤

    protected:
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;
        virtual void showEvent(QShowEvent* e) override;
        void createUi();

    private:
        void subscribeStockPriceChanges();
        void onPriceTick();
        void populateFutureList();
        void populateOptionList();

    private:
        tkb::CToolButton*                           m_pBtnContracts;
        tkb::CToolButton*                           m_pBtnFavorites;
        tkb::CToolButton*                           m_pBtnMenu;
        tkb::CLineEdit*                             m_pSearchBox;
        tkb::CHpfTable*                             m_pTable;
        tkb::CHpfTable*                             m_pFavoritesTable;
        QSharedPointer<tkb::CHpfTableModel>         m_pModel;
        QSharedPointer<tkb::CHpfTableModel>         m_pFavModel;
        tkb::CStackedWidget*                        m_pStackedLayout;
        r_int32                                         m_nLocalMarketType;
        tkq::TKSecuClass                            m_filterCategory;
        QString                                     m_strFutureExchange;
        r_int32                                     m_nFutureVarietyIndex;  // FVF_ALL/FVF_FUTURE/FVF_FUTURE_OPTION/FVF_SPREAD/>=0(品种)
        QString                                     m_strFilterCode;        // 品种代码或套利品种代码
        QString                                     m_strSearchText;
        QTimer*                                     m_pRefreshTimer;
        bool                                        m_bDataDirty;
        boost::signals2::connection                 m_priceConn;
        boost::signals2::connection                 m_favPriceConn;
        boost::signals2::connection                 m_instrumentsConn;
        boost::signals2::connection                 m_futureInstrConn;

        // stockHash → 行号索引 (价格回调直接定位, 避免 sToQs + getDataByKey)
        QHash<r_uint64, r_int32>                    m_rowIndexByStockHash;
        QHash<r_uint64, r_int32>                    m_favRowIndexByStockHash;
    }; // class CQuoteCompactListPanel
} // namespace tkc
#endif // __TKC_UI_QUOTE_CQUOTECOMPACTLISTPANEL_H__
