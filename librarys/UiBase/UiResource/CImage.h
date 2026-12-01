/**
 *  网格图片类
 *  将一个图片切成任意m*n个单元格，从左上数第奇数行且奇数列对应单元格不拉伸，其余单元格拉伸。
 *
 */

#ifndef __TKB_LIBRARYS_UIRESOURCE_CIMAGE_H__
#define __TKB_LIBRARYS_UIRESOURCE_CIMAGE_H__

#include "CThemeManager.h"
#include "IUiResourceHandler.h"
#include <utils/Template/CAutoSingletonT.h>

namespace tkb
{
    enum EPixmapDrawFlag
    {
        IDF_LIFT,   // 拉升
        IDF_TILE,   // 平铺
    };

    /**
     *    N个状态，且可以划分成 m*n 格的图片
     */
    class DLL_TRANS_UIRESOURCE CNStateGridImage : public IUiResourceHandler
    {
    public:
        CNStateGridImage(
            QString qsPixmapName,
            int nStateNum,
            const int* aryXSplits,
            int nXSplits,
            const int* aryYSplits,
            int nYSplits
        );
        virtual ~CNStateGridImage();

        void reload();
        void setImage(const QString& qsPixmap);
        void setPixmap(const QPixmap& pixmap);
        void setDrawFlag(EPixmapDrawFlag eFlag);
        void drawImage(QPainter* painter, int nState, int x, int y, int w, int h) const;
        void drawImage(QPainter* painter, int nState, const QRect& rtDest) const;

        int width() const;
        int height() const;
        QSize getSize() const;

    protected:
        CNStateGridImage(QString qsPixmapName, int nStateNum);

        virtual void themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd) override;

        void parseInput(const int* aryXSplits, int nXSplits, const int* aryYSplits, int nYSplits);
        void testUpdateBuffer(int& nCurState, QSize& cacheSize, QPixmap& bufferDstPixmap, int nState, int nDstWidth, int nDstHeight) const;
        void genDstSplits(QVector<int>* pDstVector, const QVector<int>* pSrcVector, int nLenDst, int nLenSrc) const;
        void fixEmptySplitsCase(QVector<int>* pSrcSplitFix, QVector<int>* pDstSplit, const QVector<int>* pSrcSplit, int nLenDst, int nLenSrc) const;

        const int                           c_nStates;
        const QPixmap*                      m_pPixmap;
        QString                             m_qsImgName;
        EPixmapDrawFlag                     m_eDrawFlag;
        QPixmap                             m_pixmap;
        QVector<int>                        m_vXSplits;
        QVector<int>                        m_vYSplits;
        mutable int                         m_nCurState;
        mutable QSize                       m_cacheSize;
        mutable QPixmap                     m_bufferDstPixmap;
    };


    /**
     *    1个状态，且可以划分成 m*n 格的图片
     */
    class DLL_TRANS_UIRESOURCE CGridImage : public CNStateGridImage
    {
    public:
        CGridImage(QString qsPixmapNeme,
            const int* aryXSplits,
            int nXSplits,
            const int* aryYSplits,
            int nYSplits
        );
        virtual ~CGridImage();

        void drawImage(QPainter* painter, int x, int y, int w, int h) const;
        void drawImage(QPainter* painter, const QRect& rtDst) const;
        void drawImage(QPainter* painter, int nState, int x, int y, int w, int h) const;
        void drawImage(QPainter* painter, int nState, const QRect& rtDst) const;

    protected:
        CGridImage(QString qsPixmapName);
    };


    /**
     *  N个状态，且可以划分成9宫格的图片
     */
    class DLL_TRANS_UIRESOURCE CNStateJiuGongImage : public CNStateGridImage
    {
    public:
        CNStateJiuGongImage(
            QString qsPixmapName,
            int nStateNum,
            int nXSplit1,
            int nXSplit2,
            int nYSplit1,
            int nYSplit2
        );
    };


    /**
     *  1个状态，且可以划分成9宫格的图片
     */
    class DLL_TRANS_UIRESOURCE CJiuGongImage : public CGridImage
    {
    public:
        CJiuGongImage(
            QString qsPixmapName,
            int nXSplit1,
            int nXSplit2,
            int nYSplit1,
            int nYSplit2
        );
    };


    /**
     *    N个状态，且整体绘制的图片
     */
    class DLL_TRANS_UIRESOURCE CNStateImage : public CNStateJiuGongImage
    {
    public:
        CNStateImage(QString qsPixmapName, int nStateNum);
    };


    /**
     *    1个状态，且整体绘制的图片（相当于QPixmap）
     */
    class DLL_TRANS_UIRESOURCE CImage : public CJiuGongImage
    {
    public:
        CImage(QString qsPixmapName);
    };


    /**
     *  图片管理中心
     */
    class DLL_TRANS_UIRESOURCE CImageManager : public tku::CAutoSingletonT<CImageManager>
    {
    public:
        CImageManager();
        virtual ~CImageManager();

        void addImage(CNStateGridImage* pImg);
        void removeImage(CNStateGridImage* pImg);
        void reloadAll();

    protected:
        QSet<CNStateGridImage*>             m_images;
    };
}
#endif

