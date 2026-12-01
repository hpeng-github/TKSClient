#include "CKLineStructs.h"

namespace tkb
{
    /************************************************************************/
    /* struct CKLinePaintData                                               */
    /************************************************************************/
    CKLinePaintData::CKLinePaintData()
    {
        reset();
    }

    void CKLinePaintData::reset()
    {
        m_nXCenter = -1;
        m_dOpen = tku::invalidValue<double>();
        m_dHigh = tku::invalidValue<double>();
        m_dLow = tku::invalidValue<double>();
        m_dClose = tku::invalidValue<double>();
    }

}
