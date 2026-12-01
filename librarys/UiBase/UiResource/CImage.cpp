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
        int nStateNum,
        const int* aryXSplits,
        int nXSplits,
        const int* aryYSplits,
        int nYSplits
    )
        : m_qsImgName(qsPixmapName)
        , m_pPixmap(TK_PIXMAP(qsPixmapName))
        , c_nStates(nStateNum)
        , m_eDrawFlag(IDF_LIFT)
        , m_vXSplits()
        , m_vYSplits()
        , m_nCurState(tku::invalidValue<int>())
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

    void CNStateGridImage::drawImage(QPainter* painter, int nState, int x, int y, int w, int h) const
    {
        if (nullptr != m_pPixmap)
        {
            return drawImage(painter, nState, QRect(x, y, w, h));
        }
    }

    void CNStateGridImage::drawImage(QPainter* painter, int nState, const QRect& rtDst) const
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

    int CNStateGridImage::width() const
    {
        if (nullptr != m_pPixmap)
        {
            return m_pPixmap->width() / c_nStates;
        }
        return 0;
    }

    int CNStateGridImage::height() const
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
    CNStateGridImage::CNStateGridImage(QString qsPixmapName, int nStateNum)
        : m_qsImgName(qsPixmapName)
        , m_pPixmap(TK_PIXMAP(qsPixmapName))
        , c_nStates(nStateNum)
        , m_eDrawFlag(IDF_LIFT)
        , m_vXSplits()
        , m_vYSplits()
        , m_nCurState(tku::invalidValue<int>())
        , m_cacheSize(QSize())
    {
        CImageManager::instance()->addImage(this);
    }

    void CNStateGridImage::parseInput(const int* aryXSplits, int nXSplits, const int* aryYSplits, int nYSplits)
    {
        if (nullptr == m_pPixmap)
        {
            return;
        }

        // 只取有效值存入
        int nImgWidth = m_pPixmap->width();
        int nImgHeight = m_pPixmap->height();

        m_vXSplits.push_back(0);
        for (int i = 0; i < nXSplits; ++i)
        {
            int nCurrent = aryXSplits[i];
            if (nCurrent > 0 && nCurrent < nImgWidth / c_nStates)
            {
                m_vXSplits.push_back(nCurrent);
            }
        }
        m_vXSplits.push_back(nImgWidth / c_nStates);

        m_vYSplits.push_back(0);
        for (int i = 0; i < nYSplits; ++i)
        {
            int nCurrent = aryYSplits[i];
            if (nCurrent > 0 && nCurrent < nImgHeight)
            {
                m_vYSplits.push_back(aryYSplits[i]);
            }
        }
        m_vYSplits.push_back(m_pPixmap->height());
    }

    void CNStateGridImage::testUpdateBuffer(int& nCurState, QSize& cacheSize, QPixmap& bufferDstPixmap, int nState, int nDstWidth, int nDstHeight) const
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

            int nSrcTotalWidth = m_pPixmap->width();
            int nSrcWidth = nSrcTotalWidth / c_nStates;
            int nSrcHeight = m_pPixmap->height();

            // 1. 根据新的目标大小计算目标X、Y轴上的分割点位置。
            QVector<int> vXSplitDst;
            genDstSplits(&vXSplitDst, &m_vXSplits, nDstWidth, nSrcWidth);
            QVector<int> vXSplitSrc;
            fixEmptySplitsCase(&vXSplitSrc, &vXSplitDst, &m_vXSplits, nDstWidth, nSrcWidth);

            QVector<int> vYSplitDst;
            genDstSplits(&vYSplitDst, &m_vYSplits, nDstHeight, nSrcHeight);
            QVector<int> vYSplitSrc;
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

            for (int nY = 0; nY < vYSplitDst.size() - 1; ++nY)
            {
                for (int nX = 0; nX < vXSplitDst.size() - 1; ++nX)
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
                            int yDst = rtDstPart.y();
                            yDst < rtDstPart.bottom();
                            yDst += rtSrcPart.height()
                            )
                        {
                            for (
                                int xDst = rtDstPart.x();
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

    void CNStateGridImage::genDstSplits(QVector<int>* pDstVector, const QVector<int>* pSrcVector, int nLenDst, int nLenSrc) const
    {
        if (nullptr == pDstVector || nullptr == pSrcVector || nullptr == m_pPixmap || pSrcVector->size() <= 1)
        {
            return;
        }

        // 处理pSrcVector，剔除超出nLenSrc的部分，然后按从小到大排序
        QVector<int> srcVector = *pSrcVector;
        for (int nIndex = 0; nIndex < srcVector.count(); nIndex++)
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

        int nSrcFixTotal = 0;
        for (int nIndex = 0; nIndex < srcVector.size(); nIndex += 2)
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

        int nSrcChangableTotal = nLenSrc - nSrcFixTotal;
        int nDstFixTotal = nSrcFixTotal;
        int nDstChangableTotal = nLenDst - nDstFixTotal;

        pDstVector->clear();
        pDstVector->push_back(srcVector[0]);
        pDstVector->push_back(srcVector[1]);

        int nSrcNow = 0;
        int nDstNow = 0;
        for (int nIndex = 2; nIndex < srcVector.size(); nIndex += 2)
        {
            // 每一次都将可变长度减去已经分配的长度
            // 这样避免double转int的误差累积
            int nStepSrc = srcVector[nIndex] - srcVector[nIndex - 1];
            int nStepDst = (nSrcChangableTotal != nSrcNow)
                ? (nStepSrc * (nDstChangableTotal - nDstNow) / (nSrcChangableTotal - nSrcNow))
                : 0;
            nSrcNow += nStepSrc;
            nDstNow += nStepDst;

            int nBack = pDstVector->back();
            pDstVector->push_back(nBack + nStepDst);
            if (nIndex + 1 < srcVector.size())
            {
                pDstVector->push_back(nBack + nStepDst + srcVector[nIndex + 1] - srcVector[nIndex]);
            }
        }
    }

    void CNStateGridImage::fixEmptySplitsCase(QVector<int>* pSrcSplitFix, QVector<int>* pDstSplit, const QVector<int>* pSrcSplit, int nLenDst, int nLenSrc) const
    {
        if (nullptr == pSrcSplitFix || nullptr == pDstSplit || nullptr == pSrcSplit || nullptr == m_pPixmap)
        {
            return;
        }

        // 处理pSrcVector，剔除超出nLenSrc的部分，然后按从小到大排序
        QVector<int> srcVector = *pSrcSplit;

        for (int nIndex = 0; nIndex < srcVector.count(); nIndex++)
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
    CGridImage::CGridImage(QString qsPixmapNeme, const int* aryXSplits, int nXSplits, const int* aryYSplits, int nYSplits)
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

    void CGridImage::drawImage(QPainter* painter, int x, int y, int w, int h) const
    {
        CNStateGridImage::drawImage(painter, 0, x, y, w, h);
    }

    void CGridImage::drawImage(QPainter* painter, const QRect& rtDst) const
    {
        CNStateGridImage::drawImage(painter, 0, rtDst);
    }

    void CGridImage::drawImage(QPainter* painter, int nState, int x, int y, int w, int h) const
    {
        drawImage(painter, x, y, w, h);
    }

    void CGridImage::drawImage(QPainter* painter, int nState, const QRect& rtDst) const
    {
        drawImage(painter, rtDst);
    }


    /************************************************************************/
    /* class CNStateJiuGongImage                                            */
    /************************************************************************/
    CNStateJiuGongImage::CNStateJiuGongImage(
        QString qsPixmapName,
        int nStateNum,
        int nXSplit1,
        int nXSplit2,
        int nYSplit1,
        int nYSplit2
    )
        : CNStateGridImage(qsPixmapName, nStateNum)
    {
        int aryXSplits[] = { nXSplit1, nXSplit2 };
        int aryYSplits[] = { nYSplit1, nYSplit2 };
        parseInput(aryXSplits, sizeof(aryXSplits) / sizeof(int), aryYSplits, sizeof(aryYSplits) / sizeof(int));
    }

    /************************************************************************/
    /* class CJiuGongImage                                                  */
    /************************************************************************/
    CJiuGongImage::CJiuGongImage(
        QString qsPixmapName,
        int nXSplit1,
        int nXSplit2,
        int nYSplit1,
        int nYSplit2
    )
        : CGridImage(qsPixmapName)
    {
        int aryXSplits[] = { nXSplit1, nXSplit2 };
        int aryYSplits[] = { nYSplit1, nYSplit2 };
        parseInput(aryXSplits, _countof(aryXSplits), aryYSplits, _countof(aryYSplits));
    }


    /************************************************************************/
    /* class CNStateImage                                                   */
    /************************************************************************/
    CNStateImage::CNStateImage(QString qsPixmapName, int nStateNum)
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
