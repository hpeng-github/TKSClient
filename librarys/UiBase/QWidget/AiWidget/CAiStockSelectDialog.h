/****************************************************************************
 *  @brief   选股结果对话框（可拖动，内嵌高性能选股表格）
 *
 *  @author  hxp
 *  @date    2025-12-17
 ****************************************************************************/

#ifndef __TKB_UIBASE_AIWIDGET_CAISTOCKSELECTDIALOG_H__
#define __TKB_UIBASE_AIWIDGET_CAISTOCKSELECTDIALOG_H__

#include <QtWidgets/qdialog.h>
#include <QtWidgets/qlabel.h>
#include "AiWidgetDef.h"

namespace tkb
{
    class CAiStockSelectTable;

    class DLL_TRANS_AIWIDGET CAiStockSelectDialog : public QDialog
    {
        Q_OBJECT
    public:
        CAiStockSelectDialog(QWidget* parent = nullptr);

        /// 设置待展示的股票列表
        void setStocks(const QList<SAiStockItem>& vStocks);

    signals:
        /// 双击行（查看详情）
        void stockDoubleClicked(const QString& qsCode);
        /// 请求加入/移除自选
        void watchlistToggleRequested(r_uint64 uKey, bool bAdd);

    protected:
        void paintEvent(QPaintEvent* e) override;
        void mousePressEvent(QMouseEvent* e) override;
        void mouseMoveEvent(QMouseEvent* e) override;

    private:
        CAiStockSelectTable*    m_pTable;
        QLabel*                 m_pTitle;
        QPoint                  m_dragStart;
        bool                    m_bDragging;
    };
}

#endif // __TKB_UIBASE_AIWIDGET_CAISTOCKSELECTDIALOG_H__
