/****************************************************************************
 *  @brief  ：期货交易会话 — 按交易所区分日盘+夜盘, 支持跨午夜
 *  @author  hxp
 *  @date   : 2026.12.07
 *  @notices：
 *     - CFFEX(中金所): 无夜盘, 09:30-11:30 + 13:00-15:00
 *     - SHFE/INE: 日盘 09:00-10:15,10:30-11:30,13:30-15:00 + 夜盘 21:00-02:30(跨午夜)
 *     - DCE/CZCE/GFEX: 日盘同上 + 夜盘 21:00-23:30(不跨午夜)
 ****************************************************************************/

#ifndef __TKB_LIBRARY_KLINEWIDGET_CFUTURETRADINGSESSION_H__
#define __TKB_LIBRARY_KLINEWIDGET_CFUTURETRADINGSESSION_H__

#include "CTradingSession.h"

namespace tkb
{
    class CFutureTradingSession : public CTradingSession
    {
    public:
        CFutureTradingSession(const string& strExchange, bool bNightFuture);

        virtual QVector<STimeTick> fixedTicks() const override;
        virtual QDateTime dateTimeByIndex(r_int32 idx) const override;

    private:
        void buildCFFEX();                  // 中金所: 无夜盘
        void buildSHFE_INE(bool bNight);    // 上期所/能源中心
        void buildDCE_CZCE_GFEX(bool bNight); // 大商所/郑商所/广期所

        bool m_bNightFuture;
    };
}

#endif // __TKB_LIBRARY_KLINEWIDGET_CFUTURETRADINGSESSION_H__
