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
            r_int32 nStateNum,
            const r_int32* aryXSplits,
            r_int32 nXSplits,
            const r_int32* aryYSplits,
            r_int32 nYSplits
        );
        virtual ~CNStateGridImage();

        void reload();
        void setImage(const QString& qsPixmap);
        void setPixmap(const QPixmap& pixmap);
        void setDrawFlag(EPixmapDrawFlag eFlag);
        void drawImage(QPainter* painter, r_int32 nState, r_int32 x, r_int32 y, r_int32 w, r_int32 h) const;
        void drawImage(QPainter* painter, r_int32 nState, const QRect& rtDest) const;

        r_int32 width() const;
        r_int32 height() const;
        QSize getSize() const;

    protected:
        CNStateGridImage(QString qsPixmapName, r_int32 nStateNum);

        virtual void themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd) override;

        void parseInput(const r_int32* aryXSplits, r_int32 nXSplits, const r_int32* aryYSplits, r_int32 nYSplits);
        void testUpdateBuffer(r_int32& nCurState, QSize& cacheSize, QPixmap& bufferDstPixmap, r_int32 nState, r_int32 nDstWidth, r_int32 nDstHeight) const;
        void genDstSplits(QVector<r_int32>* pDstVector, const QVector<r_int32>* pSrcVector, r_int32 nLenDst, r_int32 nLenSrc) const;
        void fixEmptySplitsCase(QVector<r_int32>* pSrcSplitFix, QVector<r_int32>* pDstSplit, const QVector<r_int32>* pSrcSplit, r_int32 nLenDst, r_int32 nLenSrc) const;

        const r_int32                           c_nStates;
        const QPixmap*                      m_pPixmap;
        QString                             m_qsImgName;
        EPixmapDrawFlag                     m_eDrawFlag;
        QPixmap                             m_pixmap;
        QVector<r_int32>                        m_vXSplits;
        QVector<r_int32>                        m_vYSplits;
        mutable r_int32                         m_nCurState;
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
            const r_int32* aryXSplits,
            r_int32 nXSplits,
            const r_int32* aryYSplits,
            r_int32 nYSplits
        );
        virtual ~CGridImage();

        void drawImage(QPainter* painter, r_int32 x, r_int32 y, r_int32 w, r_int32 h) const;
        void drawImage(QPainter* painter, const QRect& rtDst) const;
        void drawImage(QPainter* painter, r_int32 nState, r_int32 x, r_int32 y, r_int32 w, r_int32 h) const;
        void drawImage(QPainter* painter, r_int32 nState, const QRect& rtDst) const;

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
            r_int32 nStateNum,
            r_int32 nXSplit1,
            r_int32 nXSplit2,
            r_int32 nYSplit1,
            r_int32 nYSplit2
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
            r_int32 nXSplit1,
            r_int32 nXSplit2,
            r_int32 nYSplit1,
            r_int32 nYSplit2
        );
    };


    /**
     *    N个状态，且整体绘制的图片
     */
    class DLL_TRANS_UIRESOURCE CNStateImage : public CNStateJiuGongImage
    {
    public:
        CNStateImage(QString qsPixmapName, r_int32 nStateNum);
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

