/*
 *  CTableWidgetItem — QTableWidgetItem 的 UiBase 封装
 *
 *  @since: 2026-12-21
 */

#ifndef __TKB_LIBRARY_BASEWIDGET_CTABLEWIDGETITEM_H__
#define __TKB_LIBRARY_BASEWIDGET_CTABLEWIDGETITEM_H__

#include <QtWidgets/qtablewidget.h>

namespace tkb
{
    class DLL_TRANS_BASEWIDGET CTableWidgetItem : public QTableWidgetItem
    {
    public:
        explicit CTableWidgetItem(r_int32 nType = QTableWidgetItem::Type);
        explicit CTableWidgetItem(const QString& qsText, r_int32 nType = QTableWidgetItem::Type);
        virtual ~CTableWidgetItem();
    };
}

#endif // __TKB_LIBRARY_BASEWIDGET_CTABLEWIDGETITEM_H__
