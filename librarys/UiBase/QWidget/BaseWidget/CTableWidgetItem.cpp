#include "CTableWidgetItem.h"

namespace tkb
{
    CTableWidgetItem::CTableWidgetItem(r_int32 nType /*= QTableWidgetItem::Type*/)
        : QTableWidgetItem(nType)
    {
    }

    CTableWidgetItem::CTableWidgetItem(const QString& qsText, r_int32 nType /*= QTableWidgetItem::Type*/)
        : QTableWidgetItem(qsText, nType)
    {
    }

    CTableWidgetItem::~CTableWidgetItem()
    {
    }
}
