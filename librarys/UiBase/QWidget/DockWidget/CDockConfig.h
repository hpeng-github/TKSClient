#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CDOCKCONFIG_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CDOCKCONFIG_H__

#include "CDockDef.h"
#include <utils/Template/CAutoSingletonT.h>

namespace tkb
{
    class DLL_TRANS_DOCKWIDGET CDockConfig : public tku::CAutoSingletonT<CDockConfig>
    {
    public:
        CDockConfig();
        virtual ~CDockConfig();

        static EDockAttributes attributes();
        static bool testAttribute(EDockAttribute eAttribute);
        static void setAttribute(EDockAttribute eAttribute, bool bOn = true);
        static void setAttributes(EDockAttributes eAttributes);

        static EDockAutoHideFlags autoHideFlags();
        static bool testAutoHideFlag(EDockAutoHideFlag eFlag);
        static void setAutoHideFlag(EDockAutoHideFlag eFlag, bool bOn = true);
        static void setAutoHideFlags(EDockAutoHideFlags eFlags);

    protected:

        static EDockAttributes                         m_attributes;
        static EDockAutoHideFlags                      m_autoHideFlags;
    };
} // namespace tkb
#endif // __TKB_LIBRARY_CUSTOMWIDGET_CDOCKCONFIG_H__