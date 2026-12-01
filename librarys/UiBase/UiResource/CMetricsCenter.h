/****************************************************************************
 *  @brief  ：尺寸参数中心
 *  @author  hxp
 *  @date   : 2025.10.13
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKB_LIBRARYS_UIRESOURCE_CMETRICSCENTER_H__
#define __TKB_LIBRARYS_UIRESOURCE_CMETRICSCENTER_H__

#include "CThemeDef.h"

namespace tkb
{
    TK_CLS_PTR_DECL(CMetricsCenterPrivate);

    class CMetricsCenter
    {
        TK_CLS_IMPL_DECL(CMetricsCenterPrivate, CMetricsCenter);
    public:
        CMetricsCenter();
        virtual ~CMetricsCenter();

        const r_int32 getMetric(EThemeMetrics metric) const;
        const QSize& getMetrics(EThemeMetrics metric) const;
    };
}
#endif // __TKB_LIBRARYS_UIRESOURCE_CMETRICSCENTER_H__

