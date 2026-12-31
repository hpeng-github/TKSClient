#include "CListWidgetItem.h"

namespace tkb
{
    CListWidgetItem::CListWidgetItem(r_int32 nType /*= QListWidgetItem::Type*/)
        : QListWidgetItem(nullptr, nType)
    {
    }

    CListWidgetItem::CListWidgetItem(const QString& qsText, QListWidget* pView /*= nullptr*/, r_int32 nType /*= QListWidgetItem::Type*/)
        : QListWidgetItem(qsText, pView, nType)
    {
    }

    CListWidgetItem::~CListWidgetItem()
    {
    }
}
