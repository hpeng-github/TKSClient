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

        virtual void setState(int nState);
        virtual void drawBackground(QPainter* painter, const QRect& rect);

    protected:
        int                                m_nState;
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
            int nStateNum,
            const int* aryXSplits,
            int nXSplits,
            const int* aryYSplits,
            int nYSplits
        );

        void setBackgroundImage(const char* const szImageName, int nStateNum, const int* aryXSplits, int nXSplits, const int* aryYSplits, int nYSplits);
    };

    /**
     *  背景：N个状态，且可以划分成9宫格的图片
     */
    class DLL_TRANS_UIRESOURCE INStateJiuGongPainter : public IBackgroundPainterT<CNStateJiuGongImage>
    {
    public:
        INStateJiuGongPainter(
            const char* const szImageName,
            int nStateNum,
            int nXSplit1,
            int nXSplit2,
            int nYSplit1,
            int nYSplit2
        );

        void setBackgroundImage(const char* const szImageName, int nStateNum, int nXSplit1, int nXSplit2, int nYSplit1, int nYSplit2);
    };

    /**
     *  背景：1个状态，且可以划分成m*n格的图片
     */
    class DLL_TRANS_UIRESOURCE IGridPainter : public IBackgroundPainterT<CGridImage>
    {
    public:
        IGridPainter(
            const char* const szImageName,
            const int* aryXSplits,
            int nXSplits,
            const int* aryYSplits,
            int nYSplits
        );

        void setBackgroundImage(const char* const szImageName, const int* aryXSplits, int nXSplits, const int* aryYSplits, int nYSplits);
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
            int nXSplit1,
            int nXSplit2,
            int nYSplit1,
            int nYSplit2
        );

        void setBackgroundImage(const char* const szImageName, int nXSplit1, int nXSplit2, int nYSplit1, int nYSplit2);
    };

    /**
     *  背景：N个状态，且整体绘制的图片
     */
    class DLL_TRANS_UIRESOURCE INStatePainter : public IBackgroundPainterT<CNStateImage>
    {
    public:
        INStatePainter(const char* const szImageName, int nState);

        void setBackgroundImage(const char* const szImageName, int nState);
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
