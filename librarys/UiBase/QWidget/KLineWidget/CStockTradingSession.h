/****************************************************************************
 *  @brief  ：A股交易会话 — 9:30-11:30, 13:00-15:00 (240分钟)
 *  @author  hxp
 *  @date   : 2026.12.07
 ****************************************************************************/

#ifndef __TKB_LIBRARY_KLINEWIDGET_CSTOCKTRADINGSESSION_H__
#define __TKB_LIBRARY_KLINEWIDGET_CSTOCKTRADINGSESSION_H__

#include "CTradingSession.h"

namespace tkb
{
    class CStockTradingSession : public CTradingSession
    {
    public:
        CStockTradingSession();

        virtual QVector<STimeTick> fixedTicks() const override;
        virtual QDateTime dateTimeByIndex(r_int32 idx) const override;
    };
}

#endif // __TKB_LIBRARY_KLINEWIDGET_CSTOCKTRADINGSESSION_H__
