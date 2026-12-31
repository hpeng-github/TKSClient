/****************************************************************************
 *  @brief   选股结果高性能表格（基于 CHpfTable 框架）
 *
 *  @details
 *    用于 AI 选股结果展示：市场/代码/名称/最新价/涨跌幅/自选状态。
 *    定时刷新行情价格与自选状态，支持双击查看详情、右键加入/移除自选。
 *
 *  @author  hxp
 *  @date    2025-12-17
 ****************************************************************************/

#ifndef __TKB_UIBASE_AIWIDGET_CAISTOCKSELECTTABLE_H__
#define __TKB_UIBASE_AIWIDGET_CAISTOCKSELECTTABLE_H__

#include <QWidget/BaseTable/CHpfTable.h>
#include <QWidget/BaseTable/CHpfTableModel.h>
#include "AiWidgetDef.h"

#include <QSharedPointer>
#include <QHash>

namespace tkb
{
    // 前置声明
    enum EThemeColor;

    // 选股结果表格列定义
    enum EAiStockSelectCol
    {
        IDC_AI_MARKET = 0,   // 市场
        IDC_AI_CODE,         // 代码
        IDC_AI_NAME,         // 名称
        IDC_AI_PRICE,        // 最新价
        IDC_AI_CHANGE,       // 涨跌幅
        IDC_AI_WATCH,        // 自选
        IDC_AI_COL_COUNT     // 列总数
    };

    /**************************************************************************/
    /* 选股结果行数据                                                          */
    /**************************************************************************/
    class CAiStockSelectData : public IBaseTableData
    {
    public:
        explicit CAiStockSelectData(const SAiStockItem& item);

        virtual QString      key() override;
        virtual QString      getDisplayQString(r_int32 nColID) const override;
        virtual EThemeColor  getTextColor(r_int32 nColID) const override;
        virtual EAligns      alignFlag(r_int32 nColID) const override;

        QString      m_qsCode;        // 代码
        QString      m_qsName;        // 名称
        QString      m_qsMarket;      // 市场
        r_uint64     m_uKey;          // 行情唯一键
        double       m_dLastPrice;    // 最新价
        double       m_dUpDownRate;   // 涨跌幅
        bool         m_bInWatch;      // 是否已在自选
    };
    using CAiStockSelectDataQtr = QSharedPointer<CAiStockSelectData>;

    /**************************************************************************/
    /* 选股结果表格模型                                                        */
    /**************************************************************************/
    class CAiStockSelectModel : public CHpfTableModel
    {
    public:
        virtual r_int32          columnCount() const override;
        virtual QString          columnHeader(r_int32 nColID) const override;
        virtual QVariant::Type   columnType(r_int32 nColID) const override;

        /// 列排序比较：最新价/涨跌幅按数值比较，其余按字符串比较
        virtual r_int32          columnCompare(const IBaseTableDataQtr& left,
                                               const IBaseTableDataQtr& right) const override;
    };

    /**************************************************************************/
    /* 选股结果高性能表格                                                      */
    /**************************************************************************/
    class DLL_TRANS_AIWIDGET CAiStockSelectTable : public CHpfTable
    {
        Q_OBJECT
    public:
        CAiStockSelectTable(r_int32 nID, QWidget* parent = nullptr);

        /// 加载股票列表
        void loadStocks(const QList<SAiStockItem>& vStocks);
        /// 从行情数据中心刷新最新价/涨跌幅
        void refreshPrices();
        /// 刷新自选状态
        void refreshWatchlist();

    signals:
        /// 双击行（查看详情）
        void stockDoubleClicked(const QString& qsCode);
        /// 请求加入/移除自选
        void watchlistToggleRequested(r_uint64 uKey, bool bAdd);

    protected:
        virtual void adjustColumnWidth() override;
        virtual void onRefreshTick() override;
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID,
                                 r_uint64 uIntParam, QString qsParam,
                                 void* pParam) override;

    private slots:
        void onContextMenu(const QPoint& pos);

    private:
        QSharedPointer<CAiStockSelectModel>   m_pModel;
        QHash<r_uint64, r_int32>              m_rowIndexByKey;   // uKey → 行号
    };
}

#endif // __TKB_UIBASE_AIWIDGET_CAISTOCKSELECTTABLE_H__
