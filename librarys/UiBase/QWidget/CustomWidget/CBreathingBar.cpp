#include "CBreathingBar.h"
#include <QPainter>
#include <QLinearGradient>
#include <QTimer>

namespace tkb
{
    // 默认尺寸与动画参数
    static const r_int32 c_nBarWidth = 220;
    static const r_int32 c_nBarHeight = 3;
    static const r_int32 c_nTimerInterval = 30;
    static const double c_dPhaseStep = 0.10;
    static const double c_dPhaseCircle = 6.283185307179586;

    /************************************************************************/
    /* class CBreathingBar                                                  */
    /************************************************************************/
    CBreathingBar::CBreathingBar(QWidget* parent /*= nullptr*/)
        : QWidget(parent)
        , m_pTimer(nullptr)
        , m_dPhase(0.0)
    {
        setFixedSize(c_nBarWidth, c_nBarHeight);
        setAttribute(Qt::WA_TransparentForMouseEvents);

        initAnimation();
    }

    CBreathingBar::~CBreathingBar()
    {
        if (m_pTimer)
            m_pTimer->stop();
    }

    void CBreathingBar::setBarSize(r_int32 nWidth, r_int32 nHeight)
    {
        setFixedSize(nWidth, nHeight);
    }

    void CBreathingBar::initAnimation()
    {
        m_pTimer = new QTimer(this);
        connect(m_pTimer, &QTimer::timeout, this, [this]()
        {
            m_dPhase += c_dPhaseStep;
            if (m_dPhase > c_dPhaseCircle)
            {
                m_dPhase = 0.0;
            }
            update();
        });
        // 定时器由 showEvent / hideEvent 控制启停, 隐藏时不刷新以节省 CPU
    }

    void CBreathingBar::paintEvent(QPaintEvent* e)
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        // 透明度按正弦在 0.35 ~ 0.95 之间平滑呼吸
        const qreal dAlpha = 0.65 + 0.3 * qSin(m_dPhase);
        painter.setOpacity(dAlpha);

        // 两端完全透明，中间淡蓝，线条自然融入背景
        QLinearGradient gradient(0, 0, width(), 0);
        gradient.setColorAt(0.0, QColor(0x40, 0x9E, 0xFF, 0));
        gradient.setColorAt(0.5, QColor(0x6E, 0x8C, 0xFF, 180));
        gradient.setColorAt(1.0, QColor(0x8B, 0x5C, 0xF6, 0));

        painter.setPen(Qt::NoPen);
        painter.setBrush(gradient);
        painter.drawRoundedRect(QRectF(0, 0, width(), height()), height() / 2.0, height() / 2.0);
    }

    void CBreathingBar::showEvent(QShowEvent* e)
    {
        QWidget::showEvent(e);
        if (m_pTimer)
            m_pTimer->start(c_nTimerInterval);
    }

    void CBreathingBar::hideEvent(QHideEvent* e)
    {
        QWidget::hideEvent(e);
        if (m_pTimer)
            m_pTimer->stop();
    }

}
