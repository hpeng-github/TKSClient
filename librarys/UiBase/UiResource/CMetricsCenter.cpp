#include "CMetricsCenter.h"

namespace tkb
{
    /************************************************************************/
    /* class CMetricsCenterPrivate                                          */
    /************************************************************************/
    class CMetricsCenterPrivate
    {
    public:
        CMetricsCenterPrivate(CMetricsCenter* _this)
            : impl(_this)
        {

        }

        CMetricsCenter*                         impl;
    };


    /************************************************************************/
    /* class CMetricsCenter                                                 */
    /************************************************************************/
    CMetricsCenter::CMetricsCenter()
    {
        impl = boost::make_shared<CMetricsCenterPrivate>(this);
    }

    CMetricsCenter::~CMetricsCenter()
    {

    }

    const r_int32 CMetricsCenter::getMetric(EThemeMetrics metric) const
    {
        switch (metric)
        {
        case MTR_TABLE_SCROLL_BAR_WIDTH: return 6;
        default: return 0;
        }
    }

    const QSize& CMetricsCenter::getMetrics(EThemeMetrics metric) const
    {
        return QSize(0, 0);
    }

}