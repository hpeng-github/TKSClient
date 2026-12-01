/****************************************************************************
 *  @brief  ：K线 常用结构定义
 *  @author  hxp
 *  @date   : 2026.04.07
 *  @notices：
 *     - 1.0：None
 ****************************************************************************/

#ifndef __TKB_LIBRARY_KLINEWIDGET_CKLINESTRUCTS_H__
#define __TKB_LIBRARY_KLINEWIDGET_CKLINESTRUCTS_H__

namespace tkb
{
    struct CKLinePaintData
    {
        CKLinePaintData();

        void reset();

        r_int16                     m_nXCenter;
        double                      m_dOpen;
        double                      m_dHigh;
        double                      m_dLow;
        double                      m_dClose;
    };
}
#endif // __TKB_LIBRARY_KLINEWIDGET_CKLINESTRUCTS_H__