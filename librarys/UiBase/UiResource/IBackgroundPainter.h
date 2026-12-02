/**
  *  背景绘制
  *
 **/

#ifndef __TKB_LIBRARYS_UIRESOURCE_IBACKGROUNDPAINTER_H__
#define __TKB_LIBRARYS_UIRESOURCE_IBACKGROUNDPAINTER_H__

namespace tkb
{
    class CImage;
    class CGridImage;
    class CNStateImage;
    class CJiuGongImage;
    class CNStateGridImage;
    class CNStateJiuGongImage;

    /**
     *  基类
     */
    template <class TImage>
    class IBackgroundPainterT
    {
    public:
        IBackgroundPainterT();
        virtual ~IBackgroundPainterT();

        virtual void setState(r_int32 nState);
        virtual void drawBackground(QPainter* painter, const QRect& rect);

    protected:
        r_int32                                m_nState;
        TImage*                            m_pBackgroungImg;
    };

    /**
    *  背景：N个状态，且可以划分成m*n格的图片
    */
    class DLL_TRANS_UIRESOURCE INStateGridPainter : public IBackgroundPainterT<CNStateGridImage>
    {
    public:
        INStateGridPainter();
        INStateGridPainter(
            const char* const szImageName,
            r_int32 nStateNum,
            const r_int32* aryXSplits,
            r_int32 nXSplits,
            const r_int32* aryYSplits,
            r_int32 nYSplits
        );

        void setBackgroundImage(const char* const szImageName, r_int32 nStateNum, const r_int32* aryXSplits, r_int32 nXSplits, const r_int32* aryYSplits, r_int32 nYSplits);
    };

    /**
     *  背景：N个状态，且可以划分成9宫格的图片
     */
    class DLL_TRANS_UIRESOURCE INStateJiuGongPainter : public IBackgroundPainterT<CNStateJiuGongImage>
    {
    public:
        INStateJiuGongPainter(
            const char* const szImageName,
            r_int32 nStateNum,
            r_int32 nXSplit1,
            r_int32 nXSplit2,
            r_int32 nYSplit1,
            r_int32 nYSplit2
        );

        void setBackgroundImage(const char* const szImageName, r_int32 nStateNum, r_int32 nXSplit1, r_int32 nXSplit2, r_int32 nYSplit1, r_int32 nYSplit2);
    };

    /**
     *  背景：1个状态，且可以划分成m*n格的图片
     */
    class DLL_TRANS_UIRESOURCE IGridPainter : public IBackgroundPainterT<CGridImage>
    {
    public:
        IGridPainter(
            const char* const szImageName,
            const r_int32* aryXSplits,
            r_int32 nXSplits,
            const r_int32* aryYSplits,
            r_int32 nYSplits
        );

        void setBackgroundImage(const char* const szImageName, const r_int32* aryXSplits, r_int32 nXSplits, const r_int32* aryYSplits, r_int32 nYSplits);
    };

    /**
     *  背景：1个状态，且可以划分成9宫格的图片
     */
    class DLL_TRANS_UIRESOURCE IJiuGongPainter : public IBackgroundPainterT<CJiuGongImage>
    {
    public:
        IJiuGongPainter();
        IJiuGongPainter(
            const char* const szImageName,
            r_int32 nXSplit1,
            r_int32 nXSplit2,
            r_int32 nYSplit1,
            r_int32 nYSplit2
        );

        void setBackgroundImage(const char* const szImageName, r_int32 nXSplit1, r_int32 nXSplit2, r_int32 nYSplit1, r_int32 nYSplit2);
    };

    /**
     *  背景：N个状态，且整体绘制的图片
     */
    class DLL_TRANS_UIRESOURCE INStatePainter : public IBackgroundPainterT<CNStateImage>
    {
    public:
        INStatePainter(const char* const szImageName, r_int32 nState);

        void setBackgroundImage(const char* const szImageName, r_int32 nState);
    };

    /**
     *  背景：1个状态，且整体绘制的图片（相当于QImage）
     */
    class DLL_TRANS_UIRESOURCE IPainter : public IBackgroundPainterT<CImage>
    {
    public:
        IPainter(const char* const szImageName);

        void setBackgroundImage(const char* const szImageName);
    };
}
#endif
