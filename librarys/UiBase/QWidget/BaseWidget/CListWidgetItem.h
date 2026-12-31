/*
 *  CListWidgetItem — QListWidgetItem 的 UiBase 封装
 *
 *  @since: 2026-12-21
 */

#ifndef __TKB_LIBRARY_BASEWIDGET_CLISTWIDGETITEM_H__
#define __TKB_LIBRARY_BASEWIDGET_CLISTWIDGETITEM_H__

#include <QtWidgets/qlistwidget.h>

namespace tkb
{
    class DLL_TRANS_BASEWIDGET CListWidgetItem : public QListWidgetItem
    {
    public:
        explicit CListWidgetItem(r_int32 nType = QListWidgetItem::Type);
        explicit CListWidgetItem(const QString& qsText, QListWidget* pView = nullptr, r_int32 nType = QListWidgetItem::Type);
        virtual ~CListWidgetItem();
    };
}

#endif // __TKB_LIBRARY_BASEWIDGET_CLISTWIDGETITEM_H__
