#ifndef __TKC_UI_HOME_CSTOCKFILTERPOPUP_H__
#define __TKC_UI_HOME_CSTOCKFILTERPOPUP_H__

#include <QPoint>
#include <QWidget>
#include <QSharedPointer>
#include <QString>
#include <quoter/QuoteMeta.h>

namespace tkb
{
    class CHpfTable;
    class CHpfTableModel;
}

namespace tkc
{
    /// 股票过滤条件 — 由涨跌统计/涨跌分布表格的点击位置推导
    struct StockFilterCriteria
    {
        r_int32 nSegmentIndex = 0;   // 板块索引
        r_int32 nBucket = -1;        // 0-10 for dist table rows, -1 = not filtered by bucket
        r_int32 nStatus = -1;        // 0=up, 1=down, 2=flat, 3=limitUp, 4=limitDown, -1 = not filtered by status
        tkq::ESecurityDomain eDomain = tkq::TKSD_EQUITY;  // 当前域 (决定数据源)
    };

    /// 股票过滤弹窗 — 点击涨跌统计/涨跌分布单元格时弹出, 显示匹配股票列表
    class CStockFilterPopup : public QWidget
    {
    public:
        CStockFilterPopup(const StockFilterCriteria& criteria, const QPoint& globalPos, QWidget* parent = nullptr);
        ~CStockFilterPopup();

    protected:
        void paintEvent(QPaintEvent* e) override;
        void keyPressEvent(QKeyEvent* e) override;
        void focusOutEvent(QFocusEvent* e) override;

    private:
        void createUi();
        void fillTable();
        void buildTitle();

    private:
        tkb::CHpfTable*                     m_pTable;
        QSharedPointer<tkb::CHpfTableModel> m_pModel;
        QString                             m_qsTitle;
        bool                                m_bEmpty;
        StockFilterCriteria                 m_criteria;
    };

} // namespace tkc

#endif // __TKC_UI_HOME_CSTOCKFILTERPOPUP_H__
