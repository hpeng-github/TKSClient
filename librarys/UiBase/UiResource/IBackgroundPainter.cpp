#include "IBackgroundPainter.h"
#include "CImage.h"

namespace tkb
{
    /************************************************************************/
    /* class IBackgroundPainterT                                            */
    /************************************************************************/
    template <class TImage>
    IBackgroundPainterT<TImage>::IBackgroundPainterT()
        : m_pBackgroungImg(nullptr)
        , m_nState(0)
    {

    }

    template <class TImage>
    IBackgroundPainterT<TImage>::~IBackgroundPainterT()
    {
        tku::safeDeletePtr(m_pBackgroungImg);
    }

    template <class TImage>
    void IBackgroundPainterT<TImage>::drawBackground(QPainter* painter, const QRect& rect)
    {
        if (nullptr != m_pBackgroungImg)
        {
            m_pBackgroungImg->drawImage(painter, m_nState, rect);
        }
    }

    template <class TImage>
    void IBackgroundPainterT<TImage>::setState(r_int32 nState)
    {
        m_nState = nState;
    }


    /************************************************************************/
    /* class INStateGridPainter                                             */
    /************************************************************************/
    INStateGridPainter::INStateGridPainter()
        : IBackgroundPainterT<CNStateGridImage>()
    {

    }

    INStateGridPainter::INStateGridPainter(
        const char* const szImageName,
        r_int32 nStateNum,
        const r_int32* aryXSplits,
        r_int32 nXSplits,
        const r_int32* aryYSplits,
        r_int32 nYSplits
    )
        : IBackgroundPainterT<CNStateGridImage>()
    {
        setBackgroundImage(szImageName, nStateNum, aryXSplits, nXSplits, aryYSplits, nYSplits);
    }

    void INStateGridPainter::setBackgroundImage(const char* const szImageName, r_int32 nStateNum, const r_int32* aryXSplits, r_int32 nXSplits, const r_int32* aryYSplits, r_int32 nYSplits)
    {
        tku::safeDeletePtr(m_pBackgroungImg);
        if (nullptr != szImageName)
        {
            m_pBackgroungImg = new CNStateGridImage(szImageName, nStateNum, aryXSplits, nXSplits, aryYSplits, nYSplits);
        }
    }


    /************************************************************************/
    /* class INStateJiuGongPainter                                          */
    /************************************************************************/
    INStateJiuGongPainter::INStateJiuGongPainter(
        const char* const szImageName,
        r_int32 nStateNum, 
        r_int32 nXSplit1,
        r_int32 nXSplit2, 
        r_int32 nYSplit1,
        r_int32 nYSplit2
    )
        : IBackgroundPainterT<CNStateJiuGongImage>()
    {
        setBackgroundImage(szImageName, nStateNum, nXSplit1, nXSplit2, nYSplit1, nYSplit2);
    }

    void INStateJiuGongPainter::setBackgroundImage(const char* const szImageName, r_int32 nStateNum, r_int32 nXSplit1, r_int32 nXSplit2, r_int32 nYSplit1, r_int32 nYSplit2)
    {
        tku::safeDeletePtr(m_pBackgroungImg);
        if (nullptr != szImageName)
        {
            m_pBackgroungImg = new CNStateJiuGongImage(szImageName, nStateNum, nXSplit1, nXSplit2, nYSplit1, nYSplit2);
        }
    }


    /************************************************************************/
    /* class IGridPainter                                                   */
    /************************************************************************/
    IGridPainter::IGridPainter(
        const char* const szImageName,
        const r_int32* aryXSplits,
        r_int32 nXSplits,
        const r_int32* aryYSplits,
        r_int32 nYSplits
    )
        : IBackgroundPainterT<CGridImage>()
    {
        setBackgroundImage(szImageName, aryXSplits, nXSplits, aryYSplits, nYSplits);
    }

    void IGridPainter::setBackgroundImage(const char* const szImageName, const r_int32* aryXSplits, r_int32 nXSplits, const r_int32* aryYSplits, r_int32 nYSplits)
    {
        tku::safeDeletePtr(m_pBackgroungImg);
        if (nullptr != szImageName)
        {
            m_pBackgroungImg = new CGridImage(szImageName, aryXSplits, nXSplits, aryYSplits, nYSplits);
        }
    }


    /************************************************************************/
    /* class IJiuGongPainter                                                */
    /************************************************************************/
    IJiuGongPainter::IJiuGongPainter()
        : IBackgroundPainterT<CJiuGongImage>()
    {

    }


    IJiuGongPainter::IJiuGongPainter(
        const char* const szImageName,
        r_int32 nXSplit1,
        r_int32 nXSplit2,
        r_int32 nYSplit1,
        r_int32 nYSplit2
    )
        : IBackgroundPainterT<CJiuGongImage>()
    {
        setBackgroundImage(szImageName, nXSplit1, nXSplit2, nYSplit1, nYSplit2);
    }

    void IJiuGongPainter::setBackgroundImage(const char* const szImageName, r_int32 nXSplit1, r_int32 nXSplit2, r_int32 nYSplit1, r_int32 nYSplit2)
    {
        tku::safeDeletePtr(m_pBackgroungImg);
        if (nullptr != szImageName)
        {
            m_pBackgroungImg = new CJiuGongImage(szImageName, nXSplit1, nXSplit2, nYSplit1, nYSplit2);
        }
    }


    /************************************************************************/
    /* class INStatePainter                                                 */
    /************************************************************************/
    INStatePainter::INStatePainter(const char* const szImageName, r_int32 nState)
        : IBackgroundPainterT<CNStateImage>()
    {
        setBackgroundImage(szImageName, nState);
    }

    void INStatePainter::setBackgroundImage(const char* const szImageName, r_int32 nState)
    {
        tku::safeDeletePtr(m_pBackgroungImg);
        if (nullptr != szImageName)
        {
            m_pBackgroungImg = new CNStateImage(szImageName, nState);
        }
    }


    /************************************************************************/
    /* class IPainter                                                       */
    /************************************************************************/
    IPainter::IPainter(const char* const szImageName)
        : IBackgroundPainterT<CImage>()
    {
        setBackgroundImage(szImageName);
    }

    void IPainter::setBackgroundImage(const char* const szImageName)
    {
        tku::safeDeletePtr(m_pBackgroungImg);
        if (nullptr != szImageName)
        {
            m_pBackgroungImg = new CImage(szImageName);
        }
    }

}