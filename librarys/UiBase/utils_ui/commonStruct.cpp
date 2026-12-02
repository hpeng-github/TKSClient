#include "commonStruct.h"
#include <UiResource/CThemeManager.h>

namespace tkb
{
    /************************************************************************/
    /* class CSpaceInfo                                                     */
    /************************************************************************/
    CSpaceInfo::CSpaceInfo()
        : m_nLeft(0)
        , m_nTop(0)
        , m_nRight(0)
        , m_nBottom(0)
    {

    }

    CSpaceInfo::CSpaceInfo(r_int32 nLeft, r_int32 nTop, r_int32 nRight, r_int32 nBottom)
        : m_nLeft(nLeft)
        , m_nTop(nTop)
        , m_nRight(nRight)
        , m_nBottom(nBottom)
    {

    }

    r_int32 CSpaceInfo::left() const
    {
        return m_nLeft;
    }

    r_int32 CSpaceInfo::right() const
    {
        return m_nRight;
    }

    r_int32 CSpaceInfo::top() const
    {
        return m_nTop;
    }

    r_int32 CSpaceInfo::bottom() const
    {
        return m_nBottom;
    }

    r_int32 CSpaceInfo::horizontalSpace() const
    {
        return m_nLeft + m_nRight;
    }

    r_int32 CSpaceInfo::verticalSpace() const
    {
        return m_nTop + m_nBottom;
    }


    /************************************************************************/
    /* class CSimpleText                                                    */
    /************************************************************************/
    CSimpleText::CSimpleText()
        : m_qsText("")
        , m_textColor(EThemeColor::CLR_TXT_Normal)
        , m_textFont(EThemeFont::FNT_Normal)
    {

    }

    CSimpleText::CSimpleText(const QString& qsText, EThemeColor eThemeColor, EThemeFont eThemeFont)
        : m_qsText(qsText)
        , m_textColor(eThemeColor)
        , m_textFont(eThemeFont)
    {

    }

    CSimpleText::~CSimpleText()
    {

    }

    QSize CSimpleText::getSize(const QString& qsText, EThemeFont eThemeFont)
    {
        return getSize(qsText, TK_FONT(eThemeFont));
    }

    QSize CSimpleText::getSize(const QString& qsText, const QFont* pFont)
    {
        if (qsText.isEmpty() || nullptr == pFont)
        {
            return QSize(0, 0);
        }

        QFontMetrics metrics(*pFont);
        return QSize(metrics.horizontalAdvance(qsText), metrics.height());
    }

    QSize CSimpleText::getTightSize(const QString& qsText, EThemeFont eThemeFont)
    {
        return getTightSize(qsText, TK_FONT(eThemeFont));
    }

    QSize CSimpleText::getTightSize(const QString& qsText, const QFont* pFont)
    {
        if (qsText.isEmpty() || nullptr == pFont)
        {
            return QSize(0, 0);
        }

        QFontMetrics metrics(*pFont);
        QSize size = metrics.tightBoundingRect(qsText).size();
        return size;
    }

    QSize CSimpleText::getSize(bool bBold/* = false*/) const
    {
        QFont copy = TK_FNT(m_textFont);
        copy.setBold(bBold);
        return getSize(m_qsText, &copy);
    }

    QSize CSimpleText::getTightSize(bool bBold /*= false*/) const
    {
        QFont copy = TK_FNT(m_textFont);
        copy.setBold(true);
        return getTightSize(m_qsText, &copy);
    }

    void CSimpleText::drawText(QPainter* painter, r_int32 x, r_int32 y, r_int32 width, r_int32 height, r_int32 flags, bool bUnderline/* = false*/, bool bBold/* = false*/) const
    {
        if (nullptr == painter)
        {
            return;
        }

        painter->save();

        QFont font = TK_FNT(m_textFont);
        font.setBold(bBold);
        font.setUnderline(bUnderline);

        painter->setPen(QPen(TK_CLR(m_textColor)));
        painter->setFont(font);
        painter->drawText(x, y, width, height, flags, m_qsText);

        painter->restore();
    }

    void CSimpleText::drawText(QPainter* painter, const QRect& rcText, r_int32 flags, bool bUnderline/* = false*/, bool bBold/* = false*/) const
    {
        drawText(painter, rcText.left(), rcText.top(), rcText.width(), rcText.height(), flags, bUnderline, bBold);
    }

    void CSimpleText::drawText(QPainter* painter, const QRectF& rcText, r_int32 flags, bool bUnderline /*= false*/, bool bBold /*= false*/) const
    {
        if (nullptr == painter)
        {
            return;
        }

        painter->save();

        QFont font = TK_FNT(m_textFont);
        font.setBold(bBold);
        font.setUnderline(bUnderline);

        painter->setPen(QPen(TK_CLR(m_textColor)));
        painter->setFont(font);
        painter->drawText(rcText, m_qsText);

        painter->restore();
    }

    void CSimpleText::drawText(QPainter* painter, r_int32 x, r_int32 y, bool bUnderline /*= false*/, bool bBold /*= false*/) const
    {
        if (nullptr == painter)
        {
            return;
        }

        QFont font = TK_FNT(m_textFont);
        font.setBold(bBold);
        font.setUnderline(bUnderline);

        painter->setPen(QPen(TK_CLR(m_textColor)));
        painter->setFont(font);
        painter->drawText(x, y, m_qsText);
    }

    void CSimpleText::limitWidth(r_int32 nWidth, const QString& qsPostFix)
    {
        // to be modify
    }

    bool CSimpleText::limitMultiLineWidth(r_int32 nWidth, r_int32 nLineCount, const QString& qsPostFix)
    {
        CSimpleText txEllipsis(qsPostFix, m_textColor, m_textFont);
        r_int32 nEllipsisLen = txEllipsis.getSize().width();

        QStringList l = m_qsText.split(QRegularExpression("[\r\n]"));

        r_int32 nCurrLineCount = 0;
        QString qsResult = "";

        // 遍历每行
        bool bResult = true;
        for (r_int32 i = 0; i < l.size() && nCurrLineCount < nLineCount; ++i)
        {
            // 对每一行
            QString qsLine = l[i];
            if (qsLine.isEmpty())
            {
                continue;
            }

            QString qsLineResult = "";
            while (nCurrLineCount < nLineCount)
            {
                // 不断分割本行
                QString qsPart = qsLine.right(qsLine.length() - qsLineResult.length());

                if (!qsPart.isEmpty())
                {
                    CSimpleText txTemp1(qsPart, m_textColor, m_textFont);
                    txTemp1.limitWidth(nWidth, "");
                    if (nCurrLineCount == nLineCount - 1)
                    {
                        // 最后一行，且没有“……”
                        if (txTemp1.m_qsText == qsPart || qsPostFix.isEmpty())
                        {
                            // 最后一行完整保留
                            qsLineResult += txTemp1.m_qsText;
                        }
                        else
                        {
                            // 最后一行不完整，需要用“……”填充最后
                            CSimpleText txTemp2(qsPart, m_textColor, m_textFont);
                            txTemp2.limitWidth(nWidth - nEllipsisLen, "");
                            qsLineResult += (txTemp2.m_qsText + txEllipsis.m_qsText);
                            bResult = false;
                        }
                    }
                    else
                    {
                        // 非最后一行
                        qsLineResult += txTemp1.m_qsText;
                    }
                    nCurrLineCount++;
                }
                else
                {
                    break;
                }
            }

            if (!qsResult.isEmpty())
            {
                qsResult += ("\r\n" + qsLineResult);
            }
            else
            {
                qsResult = qsLineResult;
            }
        }

        m_qsText = qsResult;
        return bResult;
    }

    
    /************************************************************************/
    /* class CSimpleTextImpl                                                */
    /************************************************************************/
    CSimpleTextImpl::CSimpleTextImpl()
        : CSimpleText()
        , m_nWidth(0)
        , m_nHeight(0)
    {

    }

    CSimpleTextImpl::CSimpleTextImpl(const QString& qsText, EThemeColor eThemeColor, EThemeFont eThemeFont)
        : CSimpleText(qsText, eThemeColor, eThemeFont)
        , m_nWidth(0)
        , m_nHeight(0)
    {

    }

    CSimpleTextImpl::~CSimpleTextImpl()
    {

    }

    void CSimpleTextImpl::measure(bool bBold /*= false*/)
    {
        QSize sz = getSize(bBold);
        m_nWidth = sz.width();
        m_nHeight = sz.height();
    }


    /************************************************************************/
    /* class CPixmap                                                        */
    /************************************************************************/
    CPixmap::CPixmap()
        : QPixmap()
        , m_bRedraw(true)
    {

    }

    CPixmap::CPixmap(r_int32 w, r_int32 h)
        : QPixmap(w, h)
        , m_bRedraw(true)
    {

    }

    CPixmap::CPixmap(const QSize& size)
        : QPixmap(size)
        , m_bRedraw(true)
    {

    }

    CPixmap::CPixmap(const CPixmap& other)
        : QPixmap(other)
        , m_bRedraw(other.m_bRedraw)
    {

    }

    CPixmap::CPixmap(CPixmap&& other)
        : QPixmap(std::move(other))
        , m_bRedraw(other.m_bRedraw)
    {

    }

    CPixmap::CPixmap(const QString& fileName, const char* format /*= nullptr*/, Qt::ImageConversionFlags flags /*= Qt::AutoColor*/)
        : QPixmap(fileName, format, flags)
        , m_bRedraw(true)
    {

    }

    CPixmap::CPixmap(QPlatformPixmap* data)
        : QPixmap(data)
        , m_bRedraw(true)
    {

    }

    CPixmap::~CPixmap()
    {

    }

    CPixmap& CPixmap::operator=(const CPixmap& other)
    {
        if (this != &other)
        {
            QPixmap::operator=(other);
            m_bRedraw = other.m_bRedraw;
        }
        return *this;
    }

    void CPixmap::makeRedraw()
    {
        m_bRedraw = true;
    }

    void CPixmap::resetRedraw()
    {
        m_bRedraw = false;
    }

    bool CPixmap::redraw() const
    {
        return m_bRedraw;
    }

}