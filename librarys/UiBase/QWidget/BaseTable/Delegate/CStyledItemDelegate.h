#ifndef __TKB_LIBRARY_BASETABLE_DELEGATE_CSTYLEDITEMDELEGATE_H__
#define __TKB_LIBRARY_BASETABLE_DELEGATE_CSTYLEDITEMDELEGATE_H__

#include <QtWidgets/qstyleditemdelegate.h>

namespace tkb
{
    class DLL_TRANS_BASETABLE CStyledItemDelegate : public QStyledItemDelegate
    {
    public:
        CStyledItemDelegate(QObject* parent = nullptr);
        virtual ~CStyledItemDelegate();
    };
}

#endif // __TKB_LIBRARY_BASETABLE_DELEGATE_CSTYLEDITEMDELEGATE_H__
