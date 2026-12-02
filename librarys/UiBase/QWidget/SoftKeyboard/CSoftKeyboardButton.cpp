#include "CSoftKeyboardButton.h"
#include <UiResource/CImage.h>
#include <UiResource/CThemeManager.h>

namespace tkb
{
    /************************************************************************/
    /* class CSoftKeyboardButton                                            */
    /************************************************************************/
    CSoftKeyboardButton::CSoftKeyboardButton(r_int32 nID, const QString& qsText, QWidget* parent /*= nullptr*/)
        : CPushButton(nID, "img_softkeyboard_btn", 3, 29, 3, 27, parent)
        , m_eStyle(SOFT_KEY_STYLE_NORMAL)
        , m_bShifted(false)
        , m_bEnable(true)
    {
        m_fntNormal = TK_FNT(FNT_Normal);
        setText(qsText);
        setTextColorKey(CButtonColor(tkb::CLR_TXT_Normal, tkb::CLR_TXT_Normal, tkb::CLR_TXT_Normal, tkb::CLR_TXT_Normal));
        setFocusPolicy(Qt::NoFocus);
    }

    CSoftKeyboardButton::CSoftKeyboardButton(r_int32 nID, char c1st, char c2nd, ESoftButtonStyle eStyle, QWidget* parent /*= nullptr*/)
        : CPushButton(nID, "img_btn_key", 3, 29, 3, 27, parent)
        , m_eStyle(eStyle)
        , m_bShifted(false)
        , m_bEnable(true)
    {
        m_qs1stKey = QString(QChar(c1st));
        m_qs2ndKey = QString(QChar(c2nd));
        m_fntBig = TK_FNT(FNT_Normal);
        m_fntNormal = TK_FNT(FNT_Normal);
        m_fntSmall = TK_FNT(FNT_Normal);

        setShift(false);
        setTextColorKey(CButtonColor(tkb::CLR_BasicBase, tkb::CLR_BasicBase, tkb::CLR_BasicBase, tkb::CLR_BasicBase));
        setFocusPolicy(Qt::NoFocus);
    }

    CSoftKeyboardButton::~CSoftKeyboardButton()
    {

    }

    void CSoftKeyboardButton::setShift(bool bShifted)
    {
        m_bShifted = bShifted;

        if (SOFT_KEY_STYLE_NORMAL != m_eStyle)
        {
            setText(bShifted ? m_qs2ndKey : m_qs1stKey);
        }
    }

    void CSoftKeyboardButton::setEchoEnable(bool bEnable)
    {
        m_bEnable = bEnable;
    }

    void CSoftKeyboardButton::paintEvent(QPaintEvent* e)
    {
        CPushButton::paintEvent(e);

        QPainter painter(this);
        if (nullptr != m_pBackgroungImg)
        {
            m_pBackgroungImg->drawImage(&painter, (r_int32)m_eStatus, rect());
        }

        QRect rtInner(
            m_marginInfo.left(),
            m_marginInfo.top(),
            width() - m_marginInfo.left() - m_marginInfo.right(),
            height() - m_marginInfo.top() - m_marginInfo.bottom()
        );

        if (SOFT_KEY_STYLE_SYMBOL == m_eStyle || SOFT_KEY_STYLE_DIGIT == m_eStyle)
        {
            {
                QFont font = m_fntNormal;
                if ((TPS_HOVER == m_eStatus || TPS_DOWN == m_eStatus) && m_bEnable)
                {
                    font = m_fntBig;
                }
                QFontMetrics metrics(font);
                QSize size;
                if (m_bShifted)
                {
                    size = metrics.size(0, m_qs2ndKey);
                }
                else
                {
                    size = metrics.size(0, m_qs1stKey);
                }

                r_int32 nTextLeft = rtInner.left() + (rect().width() * 2 / 3 - size.width()) / 2 + size.width() / 6;
                r_int32 nTextTop = rtInner.top() + rtInner.height() / 8 + (rtInner.height() - size.height()) / 2;
                painter.setPen(TK_CLR(CLR_TXT_Normal));
                painter.setFont(font);

                if (m_bShifted)
                {
                    painter.drawText(nTextLeft, nTextTop, size.width(), size.height(), Qt::AlignHCenter | Qt::AlignVCenter, m_qs2ndKey);
                }
                else
                {
                    painter.drawText(nTextLeft, nTextTop, size.width(), size.height(), Qt::AlignHCenter | Qt::AlignVCenter, m_qs1stKey);
                }
            }

            {
                QFontMetrics metrics(m_fntSmall);
                QSize size;
                if (m_bShifted)
                {
                    size = metrics.size(0, m_qs2ndKey);
                }
                else
                {
                    size = metrics.size(0, m_qs1stKey);
                }
                r_int32 nTextLeft = rtInner.left() + rect().width() / 2 + (rect().width() - size.width()) / 4;
                r_int32 nTextTop = rtInner.top() + (rtInner.height() - size.height()) / 4;
                painter.setPen(TK_CLR(CLR_BasicBase));
                painter.setFont(m_fntSmall);
                if (m_bShifted)
                {
                    painter.drawText(nTextLeft, nTextTop, size.width(), size.height(), Qt::AlignHCenter | Qt::AlignVCenter, m_qs1stKey);
                }
                else
                {
                    painter.drawText(nTextLeft, nTextTop, size.width(), size.height(), Qt::AlignHCenter | Qt::AlignVCenter, m_qs2ndKey);
                }
            }
        }
        else if (SOFT_KEY_STYLE_LETTER == m_eStyle)
        {
            QFont font = m_fntNormal;
            if ((TPS_HOVER == m_eStatus || TPS_DOWN == m_eStatus) && m_bEnable)
            {
                font = m_fntBig;
            }
            QFontMetrics metrics(font);
            QSize size;
            size = metrics.size(0, text());
            r_int32 nTextLeft = rtInner.left() + (rtInner.width() - size.width()) / 2;
            r_int32 nInnerHeight = size.height();
            r_int32 nTextTop = rtInner.top() + (rtInner.height() - nInnerHeight) / 2;
            painter.setPen(TK_CLR(CLR_BasicBase));
            painter.setFont(font);

            painter.drawText(nTextLeft, nTextTop, size.width(), size.height(), Qt::AlignHCenter | Qt::AlignVCenter, text());
        }
        else
        {
            QFont font = m_fntNormal;
            if ((TPS_HOVER == m_eStatus || TPS_DOWN == m_eStatus) && m_bEnable)
            {
                font.setBold(true);
            }
            QFontMetrics metrics(font);
            QSize size = metrics.size(0, text());

            r_int32 nTextLeft = rtInner.left() + (rtInner.width() - size.width()) / 2;
            r_int32 nInnerHeight = size.height()/* + m_nLineTextSpace + m_nLineWidth*/;
            r_int32 nTextTop = rtInner.top() + (rtInner.height() - nInnerHeight) / 2;

            if (m_bShifted)
            {
                painter.setPen(TK_CLR(CLR_BasicBase));
            }
            else
            {
                painter.setPen(TK_CLR(CLR_BasicBase));
            }
            painter.setFont(font);
            painter.drawText(nTextLeft, nTextTop, size.width(), size.height(), Qt::AlignHCenter | Qt::AlignVCenter, text());
        }
    }

    void CSoftKeyboardButton::mouseMoveEvent(QMouseEvent* e)
    {
        CPushButton::mouseMoveEvent(e);
    }

    void CSoftKeyboardButton::mouseReleaseEvent(QMouseEvent* e)
    {
        CPushButton::mouseReleaseEvent(e);
    }
}