#include "CPushButton.h"
#include <UiResource/CImage.h>
#include <UiResource/CThemeManager.h>
#include <utils/Func/CTimeTool.h>

namespace tkb
{
    const r_int32 MIN_CLICK_INTERVAL = 150;

    /************************************************************************/
    /* class CPushButton                                                    */
    /************************************************************************/
    CPushButton::CPushButton(r_int32 nID, QWidget* parent /*= nullptr*/)
        : CEventWidgetT<QPushButton>(parent)
        , c_nID(nID)
        , m_iconAlign(PIA_INVALID)
    {
        init();
    }

    CPushButton::CPushButton(r_int32 nID, EThemeImage eImage, QWidget* parent /*= nullptr*/)
        : CEventWidgetT<QPushButton>(parent)
        , c_nID(nID)
    {
        init();
    }

    CPushButton::CPushButton(r_int32 nID, const QString& qsImgFile, QWidget* parent /*= nullptr*/)
        : CEventWidgetT<QPushButton>(parent)
        , c_nID(nID)
        , m_iconAlign(PIA_INVALID)
    {
        init();
        setImage(qsImgFile);
    }

    CPushButton::CPushButton(r_int32 nID, const QString& qsImgFile, const CButtonColor& color, QWidget* parent /*= nullptr*/)
        : CEventWidgetT<QPushButton>(parent)
        , c_nID(nID)
    {
        init();
    }

    CPushButton::CPushButton(r_int32 nID, const QString& qsImgFile, r_int32 nXSplit1, r_int32 nXSplit2, r_int32 nYSplit1, r_int32 nYSplit2, QWidget* parent /*= nullptr*/)
        : CEventWidgetT<QPushButton>(parent)
        , c_nID(nID)
    {
        init();
    }

    CPushButton::~CPushButton()
    {
        tku::safeDeletePtr(m_pImgIcon);
        tku::safeDeletePtr(m_p4StatusColor);
    }

    void CPushButton::init()
    {
        m_nLineWidth = 0;
        m_nLineTextSpace = 0;
        m_nTextIconSpace = 0;
        m_pImgIcon = nullptr;
        m_pBackgroungImg = nullptr;
        m_p4StatusColor = nullptr;
        m_eStatus = TPS_NORMAL;
        m_eDownStyle = BDS_NORMAL;
        m_bLeftPressed = false;
        m_nTextDirection = Qt::Horizontal;
        m_fontKey = EThemeFont::FNT_Normal;
        m_dLastClick = 0.0;
        m_nRadius = 0;
        m_iconOrTextStartPoint = QPoint(0, 0);

        m_aryTextColors[BII_NORMAL] = m_aryTextColors[BII_HOVER] = m_aryTextColors[BII_DOWN] = EThemeColor::CLR_TXT_Normal;
        m_aryTextColors[BII_DISABLED] = EThemeColor::CLR_TXT_DisableNormal;
        m_aryShadowColors[BII_NORMAL] = m_aryShadowColors[BII_HOVER] = m_aryShadowColors[BII_DOWN] = EThemeColor::CLR_TXT_Normal;
        m_aryShadowColors[BII_DISABLED] = EThemeColor::CLR_TXT_DisableNormal;

        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::StrongFocus);
        setMouseTracking(true);

        connect(this, SIGNAL(clicked(bool)), SLOT(slotClicked(bool)));
        connect(this, SIGNAL(toggled(bool)), SLOT(slotToggled(bool)));
    }

    void CPushButton::setChecked(bool bChecked)
    {
        bool bChanged = (bChecked != isChecked());
        CEventWidgetT<QPushButton>::setChecked(bChecked);

        if (!bChanged)
        {
            slotToggled(bChecked);
        }
        update();
    }

    QSize CPushButton::minimumSizeHint() const
    {
        EButtonStatus status = getButtonStatus();
        bool bBold = ((TPS_HOVER == status || TPS_DOWN == status) && showUnderline());
        CSimpleText tx(text(), getTextColor(), m_fontKey);
        QSize size = tx.getSize(bBold);
        r_int32 nWidth = 0;
        r_int32 nHeight = 0;
        if (Qt::Horizontal == m_nTextDirection)
        {
            if (nullptr != m_pImgIcon && m_nTextIconSpace >= 0)
            {
                nWidth += (m_pImgIcon->width() + m_nTextIconSpace);
                nHeight = qMax<r_int32>(nHeight, m_pImgIcon->height());
            }
            nWidth += size.width();
            nHeight = qMax<r_int32>(nHeight, size.height());
        }
        else
        {
            if (nullptr != m_pImgIcon && m_nTextIconSpace >= 0)
            {
                nWidth += qMax<r_int32>(nWidth, m_pImgIcon->width());
                nHeight += (m_pImgIcon->height() + m_nTextIconSpace);
            }
            nWidth += qMax<r_int32>(nWidth, size.width());
            nHeight += size.height();
        }
        return QSize(nWidth, nHeight);
    }

    r_int32 CPushButton::id() const
    {
        return c_nID;
    }

    void CPushButton::clearIcon()
    {
        tku::safeDeletePtr(m_pImgIcon);
        m_nTextIconSpace = 0;
        update();
    }

    void CPushButton::setIcon(const QString& qsIconFile, EIconAlign align/* = PIA_BEFORE_TEXT*/, r_int32 nTextIconSpace/* = 5*/)
    {
        tku::safeDeletePtr(m_pImgIcon);
        m_pImgIcon = new CNStateImage(qsIconFile, _C_BII_COUNT);
        m_iconAlign = align;
        m_nTextIconSpace = nTextIconSpace;
        update();
    }

    void CPushButton::setIcon(QIcon icon)
    {
        CEventWidgetT<QPushButton>::setIcon(icon);
    }

    void CPushButton::setImage(const QString& qsImgFile)
    {
        if (qsImgFile != m_qsImagFile)
        {
            m_qsImagFile = qsImgFile;

            tku::safeDeletePtr(m_pBackgroungImg);
            m_pBackgroungImg = new CNStateImage(m_qsImagFile, _C_BII_COUNT);
            resize(getLkSize());
            update();
        }
    }

    void CPushButton::setJiuGongImage(const QString& qsImgFile)
    {
        if (nullptr != m_pBackgroungImg && qsImgFile != m_qsImagFile)
        {
            if (nullptr != dynamic_cast<CNStateJiuGongImage*>(m_pBackgroungImg))
            {
                m_qsImagFile = qsImgFile;
                m_pBackgroungImg->setImage(m_qsImagFile);
                update();
            }
        }
    }

    void CPushButton::setJiuGongImageImpl(const QString& qsImgFile, r_int32 nXSplit1, r_int32 nXSplit2, r_int32 nYSplit1, r_int32 nYSplit2)
    {
        m_qsImagFile = qsImgFile;
        tku::safeDeletePtr(m_pBackgroungImg);
        m_pBackgroungImg = new CNStateJiuGongImage(m_qsImagFile, _C_BII_COUNT, nXSplit1, nXSplit2, nYSplit1, nYSplit2);
        update();
    }

    void CPushButton::setJiuGongImageImpl(const QString& qsImgFile, const QList<r_int32>& XSplitList, const QList<r_int32>& YSplitList)
    {
        m_qsImagFile = qsImgFile;
        tku::safeDeletePtr(m_pBackgroungImg);
        r_int32* aryXSplits = (r_int32*)malloc(sizeof(r_int32) * XSplitList.size());
        r_int32* aryYSplits = (r_int32*)malloc(sizeof(r_int32) * YSplitList.size());
        for (r_int32 i = 0; i < XSplitList.size(); ++i)
        {
            aryXSplits[i] = XSplitList[i];
            aryYSplits[i] = YSplitList[i];
        }
        m_pBackgroungImg = new CNStateGridImage(qsImgFile, _C_BII_COUNT, aryXSplits, XSplitList.size(), aryYSplits, YSplitList.size());
        update();
    }

    void CPushButton::setTextFontKey(EThemeFont eThemeFont)
    {
        m_fontKey = eThemeFont;
        update();
    }

    void CPushButton::setButtonColor(const CButtonColor& color)
    {
        tku::safeDeletePtr(m_p4StatusColor);
        m_p4StatusColor = new CButtonColor(color.m_normalKey, color.m_hoverKey, color.m_pressKey, color.m_disableKey);
        update();
    }

    void CPushButton::setRadius(r_int32 nRadius)
    {
        m_nRadius = nRadius;
        update();
    }

    void CPushButton::setTextColorKey(const CButtonColor& color)
    {
        m_aryTextColors[BII_NORMAL] = color.m_normalKey;
        m_aryTextColors[BII_HOVER] = color.m_hoverKey;
        m_aryTextColors[BII_DOWN] = color.m_pressKey;
        m_aryTextColors[BII_DISABLED] = color.m_disableKey;
        update();
    }

    void CPushButton::setButtonDownStyle(EDownStyle eDownStyle)
    {
        m_eDownStyle = eDownStyle;
        setCheckable(BDS_NORMAL != eDownStyle);
    }

    r_int32 CPushButton::getMinWidth() const
    {
        CSimpleText tx(text(), getTextColor(), m_fontKey);
        if (Qt::Horizontal == m_nTextDirection)
        {
            r_int32 nWidth = tx.getSize().width();
            if (nullptr != m_pImgIcon)
            {
                nWidth += (m_nTextIconSpace + m_pImgIcon->width());
            }
            return nWidth;
        }
        else
        {
            r_int32 nHeight = 0;
            for (r_int32 i = 0; i < text().size(); i++)
            {
                CSimpleText txTemp(text().mid(i, 1), getTextColor(), m_fontKey);
                QSize tempSize = txTemp.getSize();
                nHeight += tempSize.height();
            }

            if (nullptr != m_pImgIcon)
            {
                nHeight += (m_nTextIconSpace + m_pImgIcon->height());
            }
            return nHeight;
        }
    }

    EThemeColor CPushButton::getTextColor() const
    {
        return m_aryTextColors[getImageIndex()];
    }

    EThemeColor CPushButton::getTextShadowColor() const
    {
        return m_aryShadowColors[getImageIndex()];
    }

    CPushButton::EButtonStatus CPushButton::getButtonStatus() const
    {
        return m_eStatus;
    }

    void CPushButton::slotClicked(bool bClicked)
    {
        double dNow = tku::clockMSec();
        if (qAbs(dNow - m_dLastClick) < MIN_CLICK_INTERVAL)
        {
            return;
        }
        else
        {
            m_dLastClick = dNow;
        }

        deliverEvent(EVT_PUSH_BUTTON_CLICKED, c_nID, m_eStatus, text(), this);
    }

    void CPushButton::slotToggled(bool bToggled)
    {
        m_eStatus = (bToggled ? TPS_CHECKED : TPS_NORMAL);
    }

    QSize CPushButton::getLkSize() const
    {
        if (nullptr != m_pBackgroungImg)
        {
            return m_pBackgroungImg->getSize();
        }
        return QSize(0, 0);
    }

    void CPushButton::leaveEvent(QEvent* e)
    {
        CEventWidgetT<QPushButton>::leaveEvent(e);

        if (m_eStatus == TPS_HOVER)
        {
            m_eStatus = TPS_NORMAL;
        }
        else if (m_eStatus == TPS_CHECKEDHOVER)
        {
            m_eStatus = TPS_CHECKED;
        }

        update();
        //deliverEvent(EVT_PUSH_BUTTON_LEAVE, c_nID, getButtonStatus(), text(), this);
    }

    void CPushButton::mouseMoveEvent(QMouseEvent* e)
    {
        CEventWidgetT<QPushButton>::mouseMoveEvent(e);

        if (BDS_DOWN != m_eDownStyle
            || (TPS_CHECKEDHOVER != m_eStatus && TPS_CHECKED != m_eStatus))
        {
            if (TPS_DISABLED != m_eStatus)
            {
                if (TPS_NORMAL == m_eStatus)
                {
                    m_eStatus = TPS_HOVER;
                    update();
                    //deliverEvent(EVT_PUSH_BUTTON_MOUSEMOVE, c_nID, e->x(), QString::number(e->y()), this);
                }
                else if (TPS_CHECKED == m_eStatus)
                {
                    m_eStatus = TPS_CHECKEDHOVER;
                    update();
                    //deliverEvent(EVT_PUSH_BUTTON_MOUSEMOVE, c_nID, e->x(), QString::number(e->y()), this);
                }
                else if (TPS_DOWN == m_eStatus)
                {
                    //deliverEvent(EVT_PUSH_BUTTON_MOUSEDRAG, c_nID, e->x(), QString::number(e->y()), this);
                }
            }
        }
    }

    void CPushButton::mousePressEvent(QMouseEvent* e)
    {
        if (Qt::LeftButton != e->button())
        {
            CEventWidgetT<QPushButton>::mousePressEvent(e);
            return;
        }

        m_bLeftPressed = true;

        if (BDS_DOWN != m_eDownStyle
            || (TPS_CHECKEDHOVER != m_eStatus && TPS_CHECKED != m_eStatus))
        {
            m_eStatus = TPS_DOWN;
            CEventWidgetT<QPushButton>::mousePressEvent(e);
        }
    }

    void CPushButton::mouseReleaseEvent(QMouseEvent* e)
    {
        if (Qt::LeftButton != e->button())
        {
            CEventWidgetT<QPushButton>::mouseReleaseEvent(e);
            return;
        }

        if (!m_bLeftPressed)
        {
            CEventWidgetT<QPushButton>::mouseReleaseEvent(e);
            return;
        }
        else
        {
            m_bLeftPressed = false;
        }

        if (!hasFocus() && !isChecked())
        {
            m_eStatus = TPS_NORMAL;
        }
        else if (BDS_NORMAL == m_eDownStyle)
        {
            m_eStatus = rect().contains(e->pos()) ? TPS_HOVER : TPS_NORMAL;
        }
        else if (BDS_DOWNUP == m_eDownStyle)
        {
            m_eStatus = rect().contains(e->pos()) ? (isChecked() ? TPS_NORMAL : TPS_CHECKED) : (isChecked() ? TPS_CHECKED : TPS_NORMAL);
        }
        else
        {
            m_eStatus = rect().contains(e->pos()) ? TPS_CHECKED : (isChecked() ? TPS_CHECKED : TPS_NORMAL);
        }

        CEventWidgetT<QPushButton>::mouseReleaseEvent(e);

        //deliverEvent(EVT_PUSH_BUTTON_MOUSEUP, c_nID, getButtonStatus(), text(), this);
    }

    void CPushButton::paintEvent(QPaintEvent* e)
    {
        // 没有自定义颜色/图片时，走 QPushButton 默认渲染 (支持 QSS 样式表)
        if (nullptr == m_p4StatusColor && nullptr == m_pBackgroungImg)
        {
            QPushButton::paintEvent(e);
            return;
        }

        QPainter painter(this);

        if (nullptr != m_p4StatusColor)
        {
            QColor bgColor = getStatusColor();
            if (m_nRadius > 0)
            {
                painter.setRenderHint(QPainter::Antialiasing, true);
                painter.setBrush(bgColor);
                painter.setPen(Qt::NoPen);
                painter.drawRoundedRect(rect(), m_nRadius, m_nRadius);
            }
            else
            {
                painter.fillRect(rect(), bgColor);
            }
        }
        else
        {
            if (nullptr != m_pBackgroungImg)
            {
                m_pBackgroungImg->drawImage(&painter, getImageIndex(), rect());
            }
        }

        if (Qt::Horizontal == m_nTextDirection)
        {
            drawHorizontal(&painter);
        }
        else
        {
            drawVertical(&painter);
        }
    }

    void CPushButton::drawVertical(QPainter* painter)
    {
        if (nullptr != painter)
        {
            QRect rtInner(
                m_marginInfo.left(),
                m_marginInfo.top(),
                width() - m_marginInfo.left() - m_marginInfo.right(),
                height() - m_marginInfo.top() - m_marginInfo.bottom()
            );

            QSize size(0, 0);
            for (r_int32 i = 0; i < text().size(); i++)
            {
                CSimpleText txTemp(text().mid(i, 1), getTextColor(), m_fontKey);
                size.setWidth(qMax<r_int32>(size.width(), txTemp.getSize().width()));
                size.setHeight(size.height() + txTemp.getSize().height());
            }

            r_int32 nIconTop = -1;
            r_int32 nTextTop = rtInner.top() + (rtInner.height() - size.height()) / 2;

            if (nullptr != m_pImgIcon)
            {
                if (PIA_BEFORE_TEXT == m_iconAlign)
                {
                    r_int32 nTotalHeight = size.height() + m_nTextIconSpace + m_pImgIcon->height();
                    nIconTop = rtInner.top() + (rtInner.height() - nTotalHeight) / 2;
                    nTextTop = nIconTop + m_nTextIconSpace + m_pImgIcon->height();
                }
                else if (PIA_AFTER_TEXT == m_iconAlign)
                {
                    r_int32 nTotalHeight = size.height() + m_nTextIconSpace + m_pImgIcon->height();
                    nTextTop = rtInner.top() + (rtInner.height() - nTotalHeight) / 2;
                    nIconTop = nTextTop + m_nTextIconSpace + size.height();
                }

                if (nIconTop >= 0)
                {
                    m_pImgIcon->drawImage(
                        painter, getImageIndex(),
                        rtInner.left() + (rtInner.width() - m_pImgIcon->width()) / 2, nIconTop, m_pImgIcon->width(), m_pImgIcon->height()
                    );
                }

            }

            r_int32 nTempTextTop = nTextTop;

            for (r_int32 i = 0; i < text().size(); i++)
            {
                CSimpleText txTemp(text().mid(i, 1), getTextColor(), m_fontKey);
                QSize tempSize = txTemp.getSize();
                QRect rtText(rtInner.left() + (rtInner.width() - tempSize.width()) / 2, nTempTextTop, tempSize.width(), tempSize.height());
                txTemp.drawText(painter, rtText, Qt::TextSingleLine | Qt::AlignHCenter | Qt::AlignVCenter, false, false);
                nTempTextTop += tempSize.height();
            }
        }
    }

    void CPushButton::drawHorizontal(QPainter* painter)
    {
        if (nullptr != painter)
        {
            QRect rtInner(
                m_marginInfo.left(),
                m_marginInfo.top(),
                width() - m_marginInfo.left() - m_marginInfo.right(),
                height() - m_marginInfo.top() - m_marginInfo.bottom()
            );

            CSimpleText tx(text(), getTextColor(), m_fontKey);
            QSize size = tx.getSize();
            r_int32 nIconLeft = -1;
            r_int32 nIconTop = -1;
            r_int32 nTextLeft = rtInner.left() + (rtInner.width() - size.width()) / 2;

            r_int32 nLineLeft = nTextLeft;
            r_int32 nLineRight = nTextLeft + size.width();
            r_int32 nInnerHeight = text().isEmpty() ? m_marginInfo.top() : size.height();
            r_int32 nTextTop = rtInner.top() + (rtInner.height() - nInnerHeight) / 2;

            m_iconOrTextStartPoint = QPoint(nTextLeft, nTextTop);

            if (nullptr != m_pImgIcon)
            {
                if (PIA_BEFORE_TEXT == m_iconAlign)
                {
                    r_int32 nTotalWidth = size.width() + m_nTextIconSpace + m_pImgIcon->width();
                    nIconLeft = rtInner.left() + (rtInner.width() - nTotalWidth) / 2;
                    nIconTop = rtInner.top() + (rtInner.height() - m_pImgIcon->height()) / 2;

                    nTextLeft = nIconLeft + m_nTextIconSpace + m_pImgIcon->width();
                    nLineLeft = nIconLeft;
                    nLineRight = nTextLeft + size.width();

                    m_iconOrTextStartPoint = QPoint(nIconLeft, nTextTop);
                }
                else if (PIA_AFTER_TEXT == m_iconAlign)
                {
                    r_int32 nTotalWidth = size.width() + m_nTextIconSpace + m_pImgIcon->width();
                    nTextLeft = rtInner.left() + (rtInner.width() - nTotalWidth) / 2;
                    nIconLeft = nTextLeft + m_nTextIconSpace + size.width();
                    nIconTop = rtInner.top() + (rtInner.height() - m_pImgIcon->height()) / 2;

                    nLineLeft = nTextLeft;
                    nLineRight = nIconLeft + m_pImgIcon->width();

                    m_iconOrTextStartPoint = QPoint(nTextLeft, nTextTop);
                }
                else if (PIA_ABOVE_TEXT == m_iconAlign)
                {
                    r_int32 nTotalHeight = size.height() + m_nTextIconSpace + m_pImgIcon->height() + m_nLineTextSpace + m_nLineWidth;;
                    r_int32 nTotalWidth = (size.width() > m_pImgIcon->width()) ? size.width() : m_pImgIcon->width();

                    nIconLeft = rtInner.left() + (rtInner.width() - m_pImgIcon->width()) / 2;
                    nIconTop = rtInner.top() + (rtInner.height() - nTotalHeight) / 2;

                    nTextLeft = rtInner.left() + (rtInner.width() - size.width()) / 2;
                    nTextTop = nIconTop + m_pImgIcon->height() + m_nTextIconSpace;

                    nLineLeft = nTextLeft;
                    nLineRight = nTextLeft + size.width();

                    m_iconOrTextStartPoint = QPoint(nTextLeft, nTextTop);
                }

                if (nIconLeft >= 0)
                {
                    m_pImgIcon->drawImage(
                        painter, getImageIndex(),
                        nIconLeft, nIconTop, m_pImgIcon->width(), m_pImgIcon->height()
                    );
                }
            }

            QRect rtText(nTextLeft, nTextTop, size.width(), size.height());
            tx.drawText(painter, rtText, Qt::TextSingleLine | Qt::AlignHCenter | Qt::AlignVCenter, false, false);
        }
    }

    bool CPushButton::showUnderline() const
    {
        return m_nLineWidth > 0;
    }

    QColor CPushButton::getStatusColor() const
    {
        if (nullptr != m_p4StatusColor)
        {
            switch (m_eStatus)
            {
            case TPS_NORMAL:
                return TK_CLR(m_p4StatusColor->m_normalKey);

            case TPS_HOVER:
            case TPS_CHECKEDHOVER:
                return TK_CLR(m_p4StatusColor->m_hoverKey);

            case TPS_DOWN:
            case TPS_CHECKED:
                return TK_CLR(m_p4StatusColor->m_pressKey);

            case TPS_DISABLED:
                return TK_CLR(m_p4StatusColor->m_disableKey);

            default:
                return TK_CLR(m_p4StatusColor->m_normalKey);
            }
        }
        return QColor(0, 0, 0, 0);
    }

    CPushButton::EButtonIndex CPushButton::getImageIndex() const
    {
        switch (m_eStatus)
        {
        case TPS_NORMAL:
            return BII_NORMAL;

        case TPS_HOVER:
        case TPS_CHECKEDHOVER:
            return BII_HOVER;

        case TPS_DOWN:
        case TPS_CHECKED:
            return BII_DOWN;

        case TPS_DISABLED:
            return BII_DISABLED;

        default:
            return BII_NORMAL;
        }
    }

}