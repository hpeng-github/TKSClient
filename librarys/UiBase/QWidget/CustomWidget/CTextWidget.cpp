#include "CTextWidget.h"
#include <UiResource/CThemeManager.h>

namespace tkb
{
    /************************************************************************/
    /* class CTextWidget                                                    */
    /************************************************************************/
    CTextWidget::CTextWidget(const QString& qsText, QWidget* parent /*= nullptr*/)
    : CWidget("tk_textwidget", parent)
        , c_bClickable(false)
        , c_nID(-1)
        , m_qsText(qsText)
    {
        init();
    }

    CTextWidget::CTextWidget(r_int32 nID, const QString& qsText, bool bClickable, QWidget* parent /*= nullptr*/)
        : CWidget("tk_textwidget", parent)
        , c_nID(nID)
        , c_bClickable(bClickable)
        , m_qsText(qsText)
    {
        init();
    }

    CTextWidget::~CTextWidget()
    {

    }

    void CTextWidget::init()
    {
        m_nFlag = Qt::TextSingleLine | Qt::AlignHCenter | Qt::AlignVCenter;
        m_color = tkb::CLR_BasicBase;
        m_disableColor = tkb::CLR_BasicDisable;
        m_font = tkb::FNT_Normal;
        m_nLineSpace = 0;
        m_nCurrentWidth = 0;
        m_nCurrentHeight = 0;
        m_nShadowXOffset = 0;
        m_nShadowYOffset = 0;
        m_shadowColor = tkb::CLR_BasicBase;
        m_shadowDisableColor = tkb::CLR_BasicBase;
        m_bShowShadow = false;
        m_bHovered = false;
        m_bEnabled = false;
        m_bTight = false;
        m_nMaxLineCount = false;
        m_nLineSpace = getTextLineHeight() * 2 / 3;
        //m_nAttribute = ATTRIBUTE_AUTO_RESIZE;

        if (isMultiLine())
        {
            QSizePolicy policy = sizePolicy();
            policy.setHeightForWidth(true);
            setSizePolicy(policy);
        }

        setText(m_qsText);
        setAttribute(Qt::WA_TranslucentBackground);
        setMouseTracking(true);
        // setMouseEventRule(MER_BLOCK);

        if (c_bClickable)
        {
            setCursor(Qt::PointingHandCursor);
        }
        else
        {
            setCursor(Qt::ArrowCursor);
            setAttribute(Qt::WA_TransparentForMouseEvents);
        }
    }

    QString CTextWidget::getText() const
    {
        return m_qsText;
    }

    void CTextWidget::setText(const QString& qsText, const r_int32 nMaxLineCount /*= 100000*/)
    {
        m_qsText = qsText;
        m_nMaxLineCount = nMaxLineCount;
        resetCacheData();
        splitNatrualLines();
        splitShowLines(size());
        resetDefaultSize();
        update();
    }

    EThemeFont CTextWidget::getFont() const
    {
        return m_font;
    }

    EThemeColor CTextWidget::getColor() const
    {
        return m_bEnabled ? m_color : m_disableColor;
    }

    EThemeColor CTextWidget::getShadowColor() const
    {
        return m_bEnabled ? m_shadowColor : m_shadowDisableColor;
    }

    void CTextWidget::setFontKey(EThemeFont eThemeFont)
    {
        m_font = eThemeFont;
        resetCacheData();
        resetDefaultSize();
        update();
    }

    void CTextWidget::setColorKey(EThemeColor eThemeColor)
    {
        m_color = eThemeColor;
        update();
    }

    void CTextWidget::setDisableColorKey(EThemeColor eThemeColor)
    {
        m_disableColor = eThemeColor;
        update();
    }

    r_int32 CTextWidget::flag() const
    {
        return m_nFlag;
    }

    void CTextWidget::setFlag(r_int32 nFlag)
    {
        m_nFlag = nFlag;
        resetCacheData();
        splitNatrualLines();
        resetDefaultSize();
        update();
    }

    r_int32 CTextWidget::getLineSpace() const
    {
        return m_nLineSpace;
    }

    void CTextWidget::setLineSpace(r_int32 nLineSpace)
    {
        m_nLineSpace = nLineSpace;
        resetCacheData();
        resetDefaultSize();
        update();
    }

    void CTextWidget::setTight(bool bTight)
    {
        m_bTight = bTight;
        resetCacheData();
        resetDefaultSize();
        update();
    }

    void CTextWidget::setEnabled(bool bEnabled)
    {
        m_bEnabled = bEnabled;
        CWidget::setEnabled(bEnabled);
        update();
    }

    void CTextWidget::setShadowInfo(r_int32 nXOffset, r_int32 nYOffset, EThemeColor eThemeColor, EThemeColor eThemeDisableColor)
    {
        m_bShowShadow = true;
        m_nShadowXOffset = nXOffset;
        m_nShadowYOffset = nYOffset;
        m_shadowColor = eThemeColor;
        m_shadowDisableColor = eThemeDisableColor;
        update();
    }

    r_int32 CTextWidget::heightForWidth(r_int32 nWidth) const
    {
        if (nWidth == m_nCurrentWidth)
        {
            return m_nCurrentHeight;
        }

        m_nCurrentWidth = nWidth;

        r_int32 nTotalHeight = 0;
        r_int32 nCurLineCount = 0;
        for (QString qsText : m_vNatrualLines)
        {
            while (!qsText.isEmpty())
            {
                nCurLineCount++;
                if (nCurLineCount > m_nMaxLineCount)
                {
                    break;
                }

                CSimpleText txSegment(qsText, getColor(), m_font);
                txSegment.limitWidth(nWidth, "");
                qsText = qsText.right(qsText.size() - txSegment.m_qsText.size());
                nTotalHeight += ((m_bTight ? txSegment.getTightSize().height() : txSegment.getSize().height()) + m_nLineSpace);
            }
        }

        m_nCurrentHeight = nTotalHeight - m_nLineSpace;
        return m_nCurrentHeight;
    }

    QSize CTextWidget::sizeHint() const
    {
        r_int32 nWidth = 0;
        r_int32 nHeight = 0;

        for (const QString& qsText : m_vNatrualLines)
        {
            CSimpleText tx(qsText, getColor(), m_font);
            QSize lineSize = m_bTight ? tx.getTightSize() : tx.getSize();
            nWidth = qMax(nWidth, lineSize.width());
            nHeight += (lineSize.height() + m_nLineSpace);
        }
        return QSize(nWidth, nHeight - m_nLineSpace);
    }

    QSize CTextWidget::minimumSizeHint() const
    {
        return sizeHint();
    }

    r_int32 CTextWidget::textAttribute() const
    {
        return 0;
    }

    void CTextWidget::setTextAttribute(r_int32 nAttribute)
    {

    }

    void CTextWidget::paintEvent(QPaintEvent* e)
    {
        QPainter painter(this);

        if (!m_vLines.isEmpty())
        {
            r_int32 nTextTotalHeight = m_vLines.size() * getTextLineHeight() + (m_vLines.size() - 1) * m_nLineSpace;
            r_int32 nY = (height() - nTextTotalHeight) / 2;

            for (const QString& qsText : m_vLines)
            {
                if (m_bShowShadow)
                {
                    CSimpleText txShadow(qsText, getShadowColor(), m_font);
                    txShadow.drawText(&painter, m_nShadowXOffset, nY + m_nShadowYOffset, width(), getTextLineHeight(), getDrawFlag(), m_bHovered);
                }

                CSimpleText tx(qsText, getColor(), m_font);
                r_int32 nLineHeight = getTextLineHeight();
                tx.drawText(&painter, 0, nY, width(), nLineHeight, getDrawFlag(), m_bHovered);
                nY += (nLineHeight + m_nLineSpace);
            }
        }
    }

    void CTextWidget::resizeEvent(QResizeEvent* e)
    {
        CWidget::resizeEvent(e);
        if (nullptr != e)
        {
            splitShowLines(e->size());
        }
    }

    void CTextWidget::mouseMoveEvent(QMouseEvent* e)
    {
        CWidget::mouseMoveEvent(e);

        if (c_bClickable && m_bEnabled)
        {
            m_bHovered = true;
            update();
        }
        else if (nullptr != e)
        {
            e->ignore();
        }
    }

    void CTextWidget::mousePressEvent(QMouseEvent* e)
    {
        CWidget::mousePressEvent(e);

        if (nullptr != e)
        {
            if (c_bClickable && m_bEnabled)
            {
                //deliverEvent(EVT_SIMPLE_TEXT_CLICKED, static_cast<r_int32>(c_nID), 0, m_strText);
                e->accept();
            }
            else
            {
                e->ignore();
            }
        }
    }

    void CTextWidget::leaveEvent(QEvent* e)
    {
        CWidget::leaveEvent(e);

        m_bHovered = false;
        update();
    }

    void CTextWidget::showEvent(QShowEvent* e)
    {
        CWidget::showEvent(e);
    }

    void CTextWidget::scaleChanged()
    {
        resetCacheData();
        update();

        //deliverEvent(EVT_SIMPLE_TEXT_SCALE_CHANGED);
    }

    void CTextWidget::resetSize(QSize size)
    {
        resize(size);
        splitShowLines(size);
    }

    void CTextWidget::splitShowLines(QSize size)
    {
        m_vLines.clear();
        r_int32 nCurLineCount = 0;

        CSimpleText txEllipsis("……", getColor(), m_font);
        r_int32 nEllipsisLen = txEllipsis.getSize().width();

        for (r_int32 i = 0; i < m_vNatrualLines.size() && nCurLineCount < m_nMaxLineCount; ++i)
        {
            QString qsText = m_vNatrualLines[i];
            while (!qsText.isEmpty())
            {
                nCurLineCount++;
                CSimpleText txTemp(qsText, getColor(), m_font);
                if (nCurLineCount == m_nMaxLineCount && txTemp.getSize().width() > size.width())
                {
                    txTemp.limitWidth(size.width() - nEllipsisLen, "");
                    m_vLines.push_back(txTemp.m_qsText + txEllipsis.m_qsText);
                    break;
                }
                else
                {
                    txTemp.limitWidth(size.width(), "");
                    qsText = qsText.right(qsText.size() - txTemp.m_qsText.size());
                    m_vLines.push_back(txTemp.m_qsText);
                }
            }
        }
    }

    void CTextWidget::splitNatrualLines()
    {
        m_vNatrualLines.clear();
        QStringList l = m_qsText.split(QRegularExpression("[\r\n]"));
        for (r_int32 i = 0; i < l.size(); i++)
        {
            m_vNatrualLines.push_back(l[i]);
        }
    }

    void CTextWidget::resetCacheData()
    {
        m_nCurrentHeight = 0;
        m_nCurrentWidth = 0;
    }

    void CTextWidget::resetHintSize()
    {
        resetSize(sizeHint());
    }

    void CTextWidget::resetDefaultSize()
    {

    }

    void CTextWidget::resetCurrentWidthSize()
    {
        resetSize(QSize(width(), heightForWidth(width())));
    }

    r_int32 CTextWidget::getDrawFlag() const
    {
        return (m_nFlag & (~Qt::TextWordWrap | ~Qt::TextWrapAnywhere)) | Qt::TextSingleLine;
    }

    r_int32 CTextWidget::getTextLineHeight() const
    {
        CSimpleText tx("测试", getColor(), m_font);
        return m_bTight ? tx.getTightSize().height() : tx.getSize().height();
    }

    bool CTextWidget::isMultiLine() const
    {
        return (m_nFlag & Qt::TextWordWrap) || (m_nFlag & Qt::TextWrapAnywhere);
    }

}