#include "CImage.h"
#include <utils/Func/commonFunc.h>
#include <utils/Template/CAutoSingletonT.hpp>

IMPL_AUTOSINGLETONT(tkb::CImageManager);

namespace tkb
{
    /************************************************************************/
    /* class CNStateGridImage                                               */
    /************************************************************************/
    CNStateGridImage::CNStateGridImage(
        QString qsPixmapName,
        r_int32 nStateNum,
        const r_int32* aryXSplits,
        r_int32 nXSplits,
        const r_int32* aryYSplits,
        r_int32 nYSplits
    )
        : m_qsImgName(qsPixmapName)
        , m_pPixmap(TK_PIXMAP(qsPixmapName))
        , c_nStates(nStateNum)
        , m_eDrawFlag(IDF_LIFT)
        , m_vXSplits()
        , m_vYSplits()
        , m_nCurState(tku::invalidValue<r_int32>())
        , m_cacheSize(QSize())
    {
        CImageManager::instance()->addImage(this);
        parseInput(aryXSplits, nXSplits, aryYSplits, nYSplits);
    }

    CNStateGridImage::~CNStateGridImage()
    {
        CImageManager::instance()->removeImage(this);
    }

    void CNStateGridImage::setImage(const QString& qsPixmap)
    {
        m_qsImgName = qsPixmap;
        m_pPixmap = TK_PIXMAP(qsPixmap);
        m_cacheSize = QSize();
    }

    void CNStateGridImage::setPixmap(const QPixmap& pixmap)
    {
        m_qsImgName = "";
        m_pixmap = pixmap;
        m_pPixmap = &m_pixmap;
        m_cacheSize = QSize();
    }

    void CNStateGridImage::reload()
    {
        setImage(m_qsImgName);
    }

    void CNStateGridImage::setDrawFlag(EPixmapDrawFlag eFlag)
    {
        m_eDrawFlag = eFlag;
    }

    void CNStateGridImage::drawImage(QPainter* painter, r_int32 nState, r_int32 x, r_int32 y, r_int32 w, r_int32 h) const
    {
        if (nullptr != m_pPixmap)
        {
            return drawImage(painter, nState, QRect(x, y, w, h));
        }
    }

    void CNStateGridImage::drawImage(QPainter* painter, r_int32 nState, const QRect& rtDst) const
    {
        if (nullptr == m_pPixmap)
        {
            return;
        }

        testUpdateBuffer(m_nCurState, m_cacheSize, m_bufferDstPixmap, nState, rtDst.width(), rtDst.height());
        painter->drawPixmap(rtDst.x(), rtDst.y(), m_bufferDstPixmap);
    }

    QSize CNStateGridImage::getSize() const
    {
        return QSize(width(), height());
    }

    r_int32 CNStateGridImage::width() const
    {
        if (nullptr != m_pPixmap)
        {
            return m_pPixmap->width() / c_nStates;
        }
        return 0;
    }

    r_int32 CNStateGridImage::height() const
    {
        if (nullptr != m_pPixmap)
        {
            return m_pPixmap->height();
        }
        return 0;
    }


    /************************************************************************/
    /* class CNStateGridImage                                               */
    /************************************************************************/
    CNStateGridImage::CNStateGridImage(QString qsPixmapName, r_int32 nStateNum)
        : m_qsImgName(qsPixmapName)
        , m_pPixmap(TK_PIXMAP(qsPixmapName))
        , c_nStates(nStateNum)
        , m_eDrawFlag(IDF_LIFT)
        , m_vXSplits()
        , m_vYSplits()
        , m_nCurState(tku::invalidValue<r_int32>())
        , m_cacheSize(QSize())
    {
        CImageManager::instance()->addImage(this);
    }

    void CNStateGridImage::parseInput(const r_int32* aryXSplits, r_int32 nXSplits, const r_int32* aryYSplits, r_int32 nYSplits)
    {
        if (nullptr == m_pPixmap)
        {
            return;
        }

        // 只取有效值存入
        r_int32 nImgWidth = m_pPixmap->width();
        r_int32 nImgHeight = m_pPixmap->height();

        m_vXSplits.push_back(0);
        for (r_int32 i = 0; i < nXSplits; ++i)
        {
            r_int32 nCurrent = aryXSplits[i];
            if (nCurrent > 0 && nCurrent < nImgWidth / c_nStates)
            {
                m_vXSplits.push_back(nCurrent);
            }
        }
        m_vXSplits.push_back(nImgWidth / c_nStates);

        m_vYSplits.push_back(0);
        for (r_int32 i = 0; i < nYSplits; ++i)
        {
            r_int32 nCurrent = aryYSplits[i];
            if (nCurrent > 0 && nCurrent < nImgHeight)
            {
                m_vYSplits.push_back(aryYSplits[i]);
            }
        }
        m_vYSplits.push_back(m_pPixmap->height());
    }

    void CNStateGridImage::testUpdateBuffer(r_int32& nCurState, QSize& cacheSize, QPixmap& bufferDstPixmap, r_int32 nState, r_int32 nDstWidth, r_int32 nDstHeight) const
    {
        if (nullptr == m_pPixmap)
        {
            return;
        }

        // 如果目标区域大小是一个新的值，或当前state改变，则更新buffer
        // 否则不更新buffer，以后再次drawPixmap时只需要从buffer中贴到目标上，避免总是拉伸插值。
        if (
            nState != nCurState
            || cacheSize != QSize(nDstWidth, nDstHeight)
            )
        {
            nCurState = nState;
            cacheSize = QSize(nDstWidth, nDstHeight);

            r_int32 nSrcTotalWidth = m_pPixmap->width();
            r_int32 nSrcWidth = nSrcTotalWidth / c_nStates;
            r_int32 nSrcHeight = m_pPixmap->height();

            // 1. 根据新的目标大小计算目标X、Y轴上的分割点位置。
            QVector<r_int32> vXSplitDst;
            genDstSplits(&vXSplitDst, &m_vXSplits, nDstWidth, nSrcWidth);
            QVector<r_int32> vXSplitSrc;
            fixEmptySplitsCase(&vXSplitSrc, &vXSplitDst, &m_vXSplits, nDstWidth, nSrcWidth);

            QVector<r_int32> vYSplitDst;
            genDstSplits(&vYSplitDst, &m_vYSplits, nDstHeight, nSrcHeight);
            QVector<r_int32> vYSplitSrc;
            fixEmptySplitsCase(&vYSplitSrc, &vYSplitDst, &m_vYSplits, nDstHeight, nSrcHeight);

            // 2. 创建最终缓存图
            bufferDstPixmap = QPixmap(
                nDstWidth,
                nDstHeight
            );

            bufferDstPixmap.fill(
                QColor(0, 0, 0, 0)
            );

            // 3. 绘制到最终缓存图
            QPainter painter(&bufferDstPixmap);
            painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);

            QRect rtSrc(
                nState * nSrcWidth,
                0,
                nSrcWidth,
                nSrcHeight
            );

            for (r_int32 nY = 0; nY < vYSplitDst.size() - 1; ++nY)
            {
                for (r_int32 nX = 0; nX < vXSplitDst.size() - 1; ++nX)
                {
                    QRect rtDstPart(
                        vXSplitDst[nX],
                        vYSplitDst[nY],
                        vXSplitDst[nX + 1] - vXSplitDst[nX],
                        vYSplitDst[nY + 1] - vYSplitDst[nY]
                    );

                    QRect rtSrcPart(
                        rtSrc.x() + vXSplitSrc[nX],
                        rtSrc.y() + vYSplitSrc[nY],
                        vXSplitSrc[nX + 1] - vXSplitSrc[nX],
                        vYSplitSrc[nY + 1] - vYSplitSrc[nY]
                    );

                    if (IDF_LIFT == m_eDrawFlag)
                    {
                        painter.drawPixmap(
                            rtDstPart,
                            *m_pPixmap,
                            rtSrcPart
                        );
                    }
                    else if (IDF_TILE == m_eDrawFlag)
                    {
                        for (
                            r_int32 yDst = rtDstPart.y();
                            yDst < rtDstPart.bottom();
                            yDst += rtSrcPart.height()
                            )
                        {
                            for (
                                r_int32 xDst = rtDstPart.x();
                                xDst < rtDstPart.right();
                                xDst += rtSrcPart.width()
                                )
                            {
                                painter.drawPixmap(
                                    xDst,
                                    yDst,
                                    *m_pPixmap,
                                    rtSrcPart.x(),
                                    rtSrcPart.y(),
                                    rtSrcPart.width(),
                                    rtSrcPart.height()
                                );
                            }
                        }
                    }
                }
            }
        }
    }

    void CNStateGridImage::genDstSplits(QVector<r_int32>* pDstVector, const QVector<r_int32>* pSrcVector, r_int32 nLenDst, r_int32 nLenSrc) const
    {
        if (nullptr == pDstVector || nullptr == pSrcVector || nullptr == m_pPixmap || pSrcVector->size() <= 1)
        {
            return;
        }

        // 处理pSrcVector，剔除超出nLenSrc的部分，然后按从小到大排序
        QVector<r_int32> srcVector = *pSrcVector;
        for (r_int32 nIndex = 0; nIndex < srcVector.count(); nIndex++)
        {
            if (srcVector[nIndex] > nLenSrc)
            {
                srcVector.remove(nIndex);
                nIndex--;
            }
        }

        if (srcVector.last() != nLenSrc)
        {
            srcVector.push_back(nLenSrc);
        }

        if (srcVector.size() <= 1)
        {
            return;
        }

        std::sort(srcVector.begin(), srcVector.end());

        r_int32 nSrcFixTotal = 0;
        for (r_int32 nIndex = 0; nIndex < srcVector.size(); nIndex += 2)
        {
            if (nIndex + 1 < srcVector.size())
            {
                nSrcFixTotal += srcVector[nIndex + 1] - srcVector[nIndex];
            }
            else
            {
                nSrcFixTotal += nLenSrc - srcVector[nIndex];
            }
        }
        if (nSrcFixTotal > nLenDst)
        {
            return;
        }

        r_int32 nSrcChangableTotal = nLenSrc - nSrcFixTotal;
        r_int32 nDstFixTotal = nSrcFixTotal;
        r_int32 nDstChangableTotal = nLenDst - nDstFixTotal;

        pDstVector->clear();
        pDstVector->push_back(srcVector[0]);
        pDstVector->push_back(srcVector[1]);

        r_int32 nSrcNow = 0;
        r_int32 nDstNow = 0;
        for (r_int32 nIndex = 2; nIndex < srcVector.size(); nIndex += 2)
        {
            // 每一次都将可变长度减去已经分配的长度
            // 这样避免double转int的误差累积
            r_int32 nStepSrc = srcVector[nIndex] - srcVector[nIndex - 1];
            r_int32 nStepDst = (nSrcChangableTotal != nSrcNow)
                ? (nStepSrc * (nDstChangableTotal - nDstNow) / (nSrcChangableTotal - nSrcNow))
                : 0;
            nSrcNow += nStepSrc;
            nDstNow += nStepDst;

            r_int32 nBack = pDstVector->back();
            pDstVector->push_back(nBack + nStepDst);
            if (nIndex + 1 < srcVector.size())
            {
                pDstVector->push_back(nBack + nStepDst + srcVector[nIndex + 1] - srcVector[nIndex]);
            }
        }
    }

    void CNStateGridImage::fixEmptySplitsCase(QVector<r_int32>* pSrcSplitFix, QVector<r_int32>* pDstSplit, const QVector<r_int32>* pSrcSplit, r_int32 nLenDst, r_int32 nLenSrc) const
    {
        if (nullptr == pSrcSplitFix || nullptr == pDstSplit || nullptr == pSrcSplit || nullptr == m_pPixmap)
        {
            return;
        }

        // 处理pSrcVector，剔除超出nLenSrc的部分，然后按从小到大排序
        QVector<r_int32> srcVector = *pSrcSplit;

        for (r_int32 nIndex = 0; nIndex < srcVector.count(); nIndex++)
        {
            if (srcVector[nIndex] > nLenSrc)
            {
                srcVector.remove(nIndex);
                nIndex--;
            }
        }
        if (srcVector.last() != nLenSrc)
        {
            srcVector.push_back(nLenSrc);
        }

        std::sort(srcVector.begin(), srcVector.end());

        if (pDstSplit->empty())
        {
            pSrcSplitFix->clear();
            pSrcSplitFix->push_back(0);
            pSrcSplitFix->push_back(nLenSrc);

            pDstSplit->clear();
            pDstSplit->push_back(0);
            pDstSplit->push_back(nLenDst);
        }
        else
        {
            (*pSrcSplitFix) = srcVector;
        }
    }

    void CNStateGridImage::themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd)
    {
        reload();
    }


    /************************************************************************/
    /* class CGridImage                                                     */
    /************************************************************************/
    CGridImage::CGridImage(QString qsPixmapNeme, const r_int32* aryXSplits, r_int32 nXSplits, const r_int32* aryYSplits, r_int32 nYSplits)
        : CNStateGridImage(qsPixmapNeme, 1, aryXSplits, nXSplits, aryYSplits, nYSplits)
    {

    }

    CGridImage::CGridImage(QString qsPixmapName)
        : CNStateGridImage(qsPixmapName, 1)
    {

    }

    CGridImage::~CGridImage()
    {

    }

    void CGridImage::drawImage(QPainter* painter, r_int32 x, r_int32 y, r_int32 w, r_int32 h) const
    {
        CNStateGridImage::drawImage(painter, 0, x, y, w, h);
    }

    void CGridImage::drawImage(QPainter* painter, const QRect& rtDst) const
    {
        CNStateGridImage::drawImage(painter, 0, rtDst);
    }

    void CGridImage::drawImage(QPainter* painter, r_int32 nState, r_int32 x, r_int32 y, r_int32 w, r_int32 h) const
    {
        drawImage(painter, x, y, w, h);
    }

    void CGridImage::drawImage(QPainter* painter, r_int32 nState, const QRect& rtDst) const
    {
        drawImage(painter, rtDst);
    }


    /************************************************************************/
    /* class CNStateJiuGongImage                                            */
    /************************************************************************/
    CNStateJiuGongImage::CNStateJiuGongImage(
        QString qsPixmapName,
        r_int32 nStateNum,
        r_int32 nXSplit1,
        r_int32 nXSplit2,
        r_int32 nYSplit1,
        r_int32 nYSplit2
    )
        : CNStateGridImage(qsPixmapName, nStateNum)
    {
        r_int32 aryXSplits[] = { nXSplit1, nXSplit2 };
        r_int32 aryYSplits[] = { nYSplit1, nYSplit2 };
        parseInput(aryXSplits, sizeof(aryXSplits) / sizeof(r_int32), aryYSplits, sizeof(aryYSplits) / sizeof(r_int32));
    }

    /************************************************************************/
    /* class CJiuGongImage                                                  */
    /************************************************************************/
    CJiuGongImage::CJiuGongImage(
        QString qsPixmapName,
        r_int32 nXSplit1,
        r_int32 nXSplit2,
        r_int32 nYSplit1,
        r_int32 nYSplit2
    )
        : CGridImage(qsPixmapName)
    {
        r_int32 aryXSplits[] = { nXSplit1, nXSplit2 };
        r_int32 aryYSplits[] = { nYSplit1, nYSplit2 };
        parseInput(aryXSplits, _countof(aryXSplits), aryYSplits, _countof(aryYSplits));
    }


    /************************************************************************/
    /* class CNStateImage                                                   */
    /************************************************************************/
    CNStateImage::CNStateImage(QString qsPixmapName, r_int32 nStateNum)
        : CNStateJiuGongImage(qsPixmapName, nStateNum, -1, -1, -1, -1)
    {

    }


    /************************************************************************/
    /* class CImage                                                         */
    /************************************************************************/
    CImage::CImage(QString qsPixmapName)
        : CJiuGongImage(qsPixmapName, -1, -1, -1, -1)
    {

    }


    /************************************************************************/
    /* class CImageManager                                                  */
    /************************************************************************/
    CImageManager::CImageManager()
    {

    }

    CImageManager::~CImageManager()
    {

    }

    void CImageManager::addImage(CNStateGridImage* pImg)
    {
        m_images.insert(pImg);
    }

    void CImageManager::removeImage(CNStateGridImage* pImg)
    {
        m_images.remove(pImg);
    }

    void CImageManager::reloadAll()
    {
        for (QSet<CNStateGridImage*>::iterator iter = m_images.begin(); iter != m_images.end(); ++iter)
        {
            CNStateGridImage* pImg = *iter;
            if (nullptr != pImg)
            {
                pImg->reload();
            }
        }
    }

}
