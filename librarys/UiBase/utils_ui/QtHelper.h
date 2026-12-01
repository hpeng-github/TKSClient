#ifndef __TKU_UTILS_UI_QTHELPER_H__
#define __TKU_UTILS_UI_QTHELPER_H__ 

#include <utils/Func/STLHelper.h>

using QStaticTextQtr = QSharedPointer<QStaticText>;

namespace tkb
{
    template <typename Key, typename Value>
    Value getMapValue(const QHash<Key, Value>& m, const Key& key, const Value& defautV = Value())
    {
        typename QHash<Key, Value>::const_iterator iter = m.find(key);
        if (iter != m.end())
        {
            return iter.value();
        }
        return defautV;
    }
}
#endif // __TKU_UTILS_UI_QTHELPER_H__