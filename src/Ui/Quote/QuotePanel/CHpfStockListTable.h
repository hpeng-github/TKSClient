/****************************************************************************
 *  @brief  ：股票列表
 *  @author  hxp
 *  @date   : 2025.08.04
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKC_UI_QUOTEPANEL_CHPFSTOCKLISTTABLE_H__
#define __TKC_UI_QUOTEPANEL_CHPFSTOCKLISTTABLE_H__

#include <QWidget/BaseTable/CHpfTable.h>
#include <QWidget/BaseTable/CFlashDelegate.h>
#include <quoter/SecurityCategory.h>
#include <Quote/tks_QuoteStructs_Def.h>

#include <QHash>
#include <QTimer>

#include <boost/signals2.hpp>

namespace tkc
{
    // 前项声明
    class CHpfStockListTableModel;

    class CHpfStockListData;
    using CHpfStockListDataQtr = QSharedPointer<CHpfStockListData>;

    class DLL_TRANS_QUOTEPANEL CHpfStockListTable : public tkb::CHpfTable
    {
    public:
        CHpfStockListTable(r_int32 nID, QWidget* parent = nullptr, tkb::ETableFlags flags = tkb::TF_TOP_ROW_COMPLETE | tkb::TF_SHOW_PLACEHOLDER | tkb::TF_SHOW_HEADER_SEPARATOR);
        virtual ~CHpfStockListTable();

        CHpfStockListDataQtr getDataByKey(const QString& qsKey) const;
        CHpfStockListDataQtr getDataByIndex(r_int32 nRowIndex) const;

        void setCategoryFilter(tkq::TKSecuClass id);
        void loadWatchlist();

        /// 加载假期货数据 (按交易所+品种过滤)
        void loadFakeFutures(const QString& exchange, r_int32 nVarietyIndex = -1);

    protected:
        void setTableModel(QSharedPointer<CHpfStockListTableModel> pModel);
        virtual void adjustColumnWidth() override;
        virtual void onRefreshTick() override;  // 3s 定时器统一刷新
        virtual void showEvent(QShowEvent* e) override;
        virtual void hideEvent(QHideEvent* e) override;

    private:
        void loadInstruments();
        void applyCachedPrices();
        void onContextMenu(const QPoint& pos);
        void onPriceChanged(const std::vector<tks::CStockInstrumentPricePtr>& prices);
        void onFakePriceTick();  // 假期货数据定时刷新

        /// 获取具体模型类型 (基类 m_pModel 的 cast 快捷方式)
        inline QSharedPointer<CHpfStockListTableModel> model() const
        { return qSharedPointerCast<CHpfStockListTableModel>(m_pModel); }

        /// 从 CUserSettings 读取刷新间隔 (毫秒)
        r_int32 loadRefreshInterval() const;

        boost::signals2::scoped_connection                      m_instrumentsConn;
        boost::signals2::scoped_connection                      m_watchlistConn;
        boost::signals2::scoped_connection                      m_priceConn;
        boost::signals2::scoped_connection                      m_settingsConn;
        tkq::TKSecuClass                                        m_filterCategory;
        bool                                                    m_bWatchlistMode;

        // ── 最新价闪烁 (仅最新价列, 时间驱动衰变) ──────────────────
        tkb::CFlashDelegateQtr                                  m_pFlashDelegate;
        QTimer*                                                 m_pFlashTimer;  // 闪烁动画定时器(50ms, 仅闪烁活跃时运行)
        void onFlashTick();  // 闪烁动画回调: 清理过期闪烁 + 重绘(不更新数据)

        // ── stockHash → 行号索引 ──
        QHash<r_uint64, r_int32>                                 m_rowIndexByStockHash;

        // ── 假期货数据 ──
        bool                                                    m_bFakeFutureMode;
        QTimer*                                                 m_pFakeTimer;
    }; // class CHpfStockListTable
} // namespace tkc
#endif // __TKC_UI_QUOTEPANEL_CHPFSTOCKLISTTABLE_H__
