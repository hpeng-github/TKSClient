/****************************************************************************
 *  @brief  ：期货列表 (独立于股票, 直接使用 CFutureInstrumentDetail/Price)
 *  @date   : 2026.12.04
 ****************************************************************************/

#ifndef __TKC_UI_QUOTEPANEL_CHPFFUTURELISTTABLE_H__
#define __TKC_UI_QUOTEPANEL_CHPFFUTURELISTTABLE_H__

#include <QWidget/BaseTable/CHpfTable.h>
#include <QWidget/BaseTable/CFlashDelegate.h>
#include <Quote/tks_QuoteStructs_Def.h>
#include "CHpfFutureListTableModel.h"

#include <QHash>
#include <QTimer>

#include <boost/signals2.hpp>

namespace tkc
{
    class CHpfFutureListTableModel;

    /// 期货品种过滤模式
    enum FutureVarietyFilter
    {
        FVF_ALL       = -1,  // 全部 (期货+期权+套利)
        FVF_FUTURE    = -2,  // 仅期货
        FVF_FUTURE_OPTION = -3,  // 仅期货期权
        FVF_SPREAD    = -4,  // 仅套利合约
    };

    class DLL_TRANS_QUOTEPANEL CHpfFutureListTable : public tkb::CHpfTable
    {
    public:
        CHpfFutureListTable(r_int32 nID, QWidget* parent = nullptr,
            tkb::ETableFlags flags = tkb::TF_HPF_COMMON | tkb::TF_SHOW_HEADER_SEPARATOR);
        virtual ~CHpfFutureListTable();

        CHpfFutureListDataQtr getDataByKey(const QString& qsKey) const;
        CHpfFutureListDataQtr getDataByIndex(r_int32 nRowIndex) const;

        /// 加载期货合约数据 (按交易所+品种过滤)
        /// nVarietyIndex: FVF_ALL=全部, FVF_FUTURE=仅期货, FVF_FUTURE_OPTION=仅期货期权, FVF_SPREAD=仅套利, >=0=具体品种索引
        /// qsSpreadFilter: 套利品种代码 (仅 FVF_SPREAD 时有效, 空=全部套利)
        void loadFutureInstruments(const QString& exchange, r_int32 nVarietyIndex = FVF_ALL,
                                   const QString& qsSpreadFilter = QString());

    protected:
        void setTableModel(QSharedPointer<CHpfFutureListTableModel> pModel);
        virtual void adjustColumnWidth() override;
        virtual void onRefreshTick() override;

    private:
        void applyCachedPrices();
        void onContextMenu(const QPoint& pos);
        void onFuturePriceChanged(const std::vector<tks::CFutureInstrumentPricePtr>& prices);

        inline QSharedPointer<CHpfFutureListTableModel> model() const
        { return qSharedPointerCast<CHpfFutureListTableModel>(m_pModel); }

        r_int32 loadRefreshInterval() const;

        // 品种过滤辅助: 检查合约代码是否属于指定品种 (修复短前缀误匹配)
        static bool matchVariety(const QString& qsCode, const QString& qsPrefix);

        // 未知品种检测: 发现不在品种定义中的新品种时界面提示一次
        void detectUnknownVarieties(const QString& exchange, r_int32 nExchIdx,
            boost::shared_ptr<const std::vector<tks::CFutureInstrumentDetailPtr> > futures);

        /// 从对象池获取或新建数据行 (避免重复堆分配)
        CHpfFutureListDataQtr getOrCreateListData();

        QString                                                 m_strFutureExchange;
        r_int32                                                 m_nFutureVarietyIndex;

        boost::signals2::scoped_connection                      m_futureInstrumentsConn;
        boost::signals2::scoped_connection                      m_futurePriceConn;
        boost::signals2::scoped_connection                      m_settingsConn;

        tkb::CFlashDelegateQtr                                  m_pFlashDelegate;
        QTimer*                                                 m_pFlashTimer;
        void onFlashTick();

        QHash<r_uint64, r_int32>                                m_rowIndexByHash;
        QList<CHpfFutureListDataQtr>                            m_recycledData;
        QHash<QString, QVector<r_int32>>                        m_columnWidthCache;  // 按交易所缓存列宽
    };
} // namespace tkc
#endif // __TKC_UI_QUOTEPANEL_CHPFFUTURELISTTABLE_H__
