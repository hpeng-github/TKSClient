#include "CCheckBox.h"
#include <utils/Func/CMathex.h>
#include <UiResource/CThemeManager.h>
#include <QPainter>
#include <QPainterPath>
#include <QVariantAnimation>
#include <QEasingCurve>

namespace tkb
{
    // 勾选框指示器尺寸与文字间距
    static const r_int32 c_nIndicatorSize = 18;
    static const r_int32 c_nTextSpacing = 10;

    // 勾选动画时长（毫秒）
    static const r_int32 c_nAnimDuration = 180;

    // 颜色线性插值
    static QColor lerpColor(const QColor& from, const QColor& to, qreal t)
    {
        return QColor(
            qRound(from.red() + (to.red() - from.red()) * t),
            qRound(from.green() + (to.green() - from.green()) * t),
            qRound(from.blue() + (to.blue() - from.blue()) * t));
    }

    /************************************************************************/
    /* class CCheckBox                                                      */
    /************************************************************************/
    CCheckBox::CCheckBox(r_int32 nID, QWidget* parent /*= nullptr*/)
        : CEventWidgetT<QCheckBox>(parent)
        , c_nID(nID)
        , m_fontKey(EThemeFont::FNT_Normal)
        , m_textColorKey(EThemeColor::CLR_TXT_Normal)
        , m_textColor()
        , m_callback(CheckChangeCallback())
        , m_pAnim(nullptr)
        , m_dProgress(0.0)
    {
        setCursor(Qt::PointingHandCursor);
        connect(this, SIGNAL(toggled(bool)), SLOT(slotToggled(bool)));
        initAnimation();
        resetStyleSheet();
    }

    CCheckBox::CCheckBox(r_int32 nID, const QString& qsText, QWidget* parent /*= nullptr*/)
        : CEventWidgetT<QCheckBox>(parent)
        , c_nID(nID)
        , m_fontKey(EThemeFont::FNT_Normal)
        , m_textColorKey(EThemeColor::CLR_TXT_Normal)
        , m_textColor()
        , m_callback(CheckChangeCallback())
        , m_pAnim(nullptr)
        , m_dProgress(0.0)
    {
        setText(qsText);
        setCursor(Qt::PointingHandCursor);
        connect(this, SIGNAL(toggled(bool)), SLOT(slotToggled(bool)));
        initAnimation();
        resetStyleSheet();
    }

    CCheckBox::~CCheckBox()
    {

    }

    void CCheckBox::setFontKey(EThemeFont eThemeFont)
    {
        if (eThemeFont != m_fontKey)
        {
            m_fontKey = eThemeFont;
            resetStyleSheet();
        }
    }

    void CCheckBox::setTextColorKey(EThemeColor eThemeColor)
    {
        m_textColorKey = eThemeColor;
        m_textColor = QColor();
        update();
    }

    void CCheckBox::setTextColor(const QColor& color)
    {
        m_textColor = color;
        update();
    }

    void CCheckBox::setCheckChangeCallbackFunc(const CheckChangeCallback& cb)
    {
        m_callback = cb;
    }

    void CCheckBox::slotToggled(bool bChecked)
    {
        // 勾选/取消勾选时播放动画
        if (nullptr != m_pAnim)
        {
            m_pAnim->stop();
            m_pAnim->setStartValue(m_dProgress);
            m_pAnim->setEndValue(bChecked ? 1.0 : 0.0);
            m_pAnim->start();
        }
        else
        {
            m_dProgress = bChecked ? 1.0 : 0.0;
            update();
        }

        if (m_callback)
        {
            m_callback(bChecked);
        }
    }

    void CCheckBox::initAnimation()
    {
        m_pAnim = new QVariantAnimation(this);
        m_pAnim->setDuration(c_nAnimDuration);
        m_pAnim->setEasingCurve(QEasingCurve::OutCubic);

        connect(m_pAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant& value)
        {
            m_dProgress = value.toReal();
            update();
        });
    }

    bool CCheckBox::hitButton(const QPoint& pos) const
    {
        // 整个控件都可点击，避免走样式表的子控件区域计算
        return rect().contains(pos);
    }

    QSize CCheckBox::sizeHint() const
    {
        const QFontMetrics fm(font());
        const r_int32 nTextWidth = fm.horizontalAdvance(text());
        const r_int32 nHeight = qMax(c_nIndicatorSize, fm.height()) + 2;
        return QSize(c_nIndicatorSize + c_nTextSpacing + nTextWidth + 2, nHeight);
    }

    void CCheckBox::paintEvent(QPaintEvent* e)
    {
        QPainter painter(this);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

        // 指示器
        const QRectF rcIndicator(0.5, (height() - c_nIndicatorSize) / 2.0 + 0.5, c_nIndicatorSize - 1, c_nIndicatorSize - 1);

        const QColor* pClrPrimary = TK_COLOR(EThemeColor::CLR_PrimaryNormal);
        const QColor clrPrimary = (nullptr != pClrPrimary) ? *pClrPrimary : QColor(0x40, 0x9E, 0xFF);

        // 按动画进度插值边框与填充色，实现勾选时颜色渐变
        const qreal dProgress = qBound(0.0, m_dProgress, 1.0);
        QColor clrBorder = lerpColor(QColor(0x94, 0xA3, 0xB8), clrPrimary, dProgress);
        QColor clrFill = lerpColor(QColor(0xFF, 0xFF, 0xFF), clrPrimary, dProgress);
        if (tku::isLessEqual(dProgress, 0.0) && underMouse())
        {
            clrBorder = clrPrimary;
        }

        painter.setPen(QPen(clrBorder, 1));
        painter.setBrush(clrFill);
        painter.drawRoundedRect(rcIndicator, 4, 4);

        // 对勾：随进度逐段描绘（先竖再提），几何按指示器尺寸等比计算
        if (tku::isGreaterThanZero(dProgress))
        {
            const qreal dSize = rcIndicator.width();
            const QPointF ptStart(rcIndicator.left() + dSize * 0.25, rcIndicator.top() + dSize * 0.53);
            const QPointF ptCorner(rcIndicator.left() + dSize * 0.43, rcIndicator.top() + dSize * 0.70);
            const QPointF ptEnd(rcIndicator.left() + dSize * 0.75, rcIndicator.top() + dSize * 0.31);

            const qreal dDown = qBound(0.0, dProgress / 0.45, 1.0);
            const qreal dUp = qBound(0.0, (dProgress - 0.45) / 0.55, 1.0);

            QPainterPath path;
            path.moveTo(ptStart);
            path.lineTo(ptStart + (ptCorner - ptStart) * dDown);
            if (tku::isGreaterThanZero(dUp))
            {
                path.lineTo(ptCorner + (ptEnd - ptCorner) * dUp);
            }

            painter.setOpacity(dProgress);
            painter.setPen(QPen(QColor(0xFF, 0xFF, 0xFF), 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            painter.setBrush(Qt::NoBrush);
            painter.drawPath(path);
            painter.setOpacity(1.0);
        }

        // 文字
        QColor clrText = m_textColor;
        if (!clrText.isValid())
        {
            const QColor* pClrText = TK_COLOR(m_textColorKey);
            clrText = (nullptr != pClrText) ? *pClrText : QColor(0x6B, 0x72, 0x80);
        }
        if (!isEnabled())
        {
            clrText.setAlpha(120);
        }

        painter.setPen(clrText);
        painter.setFont(font());
        const QRect rcText(c_nIndicatorSize + c_nTextSpacing, 0, width() - c_nIndicatorSize - c_nTextSpacing, height());
        painter.drawText(rcText, Qt::AlignLeft | Qt::AlignVCenter, text());
    }

    void CCheckBox::scaleChanged()
    {
        resetStyleSheet();
    }

    void CCheckBox::themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd)
    {
        resetStyleSheet();
    }

    void CCheckBox::resetStyleSheet()
    {
        const QFont* pFont = TK_FONT(m_fontKey);
        if (nullptr != pFont)
        {
            setFont(*pFont);
        }

        update();
    }

}
