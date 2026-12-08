/****************************************************************************
 *  @brief  ：K线绘制 辅助类
 *  @author  hxp
 *  @date   : 2026.04.07
 *  @notices：
 *     - 1.0：None
 ****************************************************************************/

#ifndef __TKB_LIBRARY_KLINEWIDGET_CKLINEPAINTER_H__
#define __TKB_LIBRARY_KLINEWIDGET_CKLINEPAINTER_H__

#include <Quote/tks_QuoteStructs_Def.h>
#include <utils/Func/CTypes.h>
#include "CKLineGraphWidget.h"
#include "CTradingSession.h"

namespace tkb
{
    class CKLinePainter
    {
    public:
        CKLinePainter();
        ~CKLinePainter();

        static void drawKLine(QPainter* painter, const QRect& rt, r_int32 nStart, r_int32 nEnd,
                              const map<r_int32, tks::CDailyKLinePtr>& klines, EKLineMode nMode = KLINE_MODE_DAILY);

        // 分时图绘制: 价格线+均价线+昨收虚线+填充
        static void drawTimeShare(QPainter* painter, const QRect& rt,
                                  const vector<tks::CTimeShareKLinePtr>& klines,
                                  const CTradingSessionPtr& ptrSession,
                                  double dPreClose = 0.0, double dHalfRange = 0.0);

    private:
        static void drawMALines(QPainter* painter, const QRect& rect,
            const vector<double>& closes, double dMin, double dMax,
            double dRatioX, r_int32 nStart);
    };
}
#endif // __TKB_LIBRARY_KLINEWIDGET_CKLINEPAINTER_H__