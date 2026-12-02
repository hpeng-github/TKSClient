#include "CThemeAnimationWidget.h"

namespace tkb
{
    /************************************************************************/
    /* class CThemeAnimationWidgetPrivate                                   */
    /************************************************************************/
    class CThemeAnimationWidgetPrivate : public QObject
    {
    public:
        CThemeAnimationWidgetPrivate(CThemeAnimationWidget* _this)
            : impl(_this)
            , m_dEndRadius(0.01)
        {

        }

        CThemeAnimationWidget*                              impl;
        double                                              m_dEndRadius;
        QPoint                                              m_centerPos;
        QImage                                              m_oldWindowBackground;
        QImage                                              m_newWindowBackground;
    };


    /************************************************************************/
    /* class CThemeAnimationWidget                                          */
    /************************************************************************/
    CThemeAnimationWidget::CThemeAnimationWidget(QWidget* parent)
        : Super("theme_animation_widget", parent, true)
        , m_radius(0.0)
    {
        impl = boost::make_shared<CThemeAnimationWidgetPrivate>(this);
    }

    CThemeAnimationWidget::~CThemeAnimationWidget()
    {

    }

    void CThemeAnimationWidget::startAnimation(r_int32 nMsec)
    {
        QPropertyAnimation* themeChangeAnimation = new QPropertyAnimation(this, "radius");
        themeChangeAnimation->setDuration(nMsec);
        themeChangeAnimation->setEasingCurve(QEasingCurve::InOutSine);
        connect(themeChangeAnimation, &QPropertyAnimation::finished, this, [=]() {
            Q_EMIT sigAnimationFinished();
            this->deleteLater();
            });
        connect(themeChangeAnimation, &QPropertyAnimation::valueChanged, this, [=](const QVariant& value) { update(); });
        themeChangeAnimation->setStartValue(0);
        themeChangeAnimation->setEndValue(impl->m_dEndRadius);
        themeChangeAnimation->start(QAbstractAnimation::DeleteWhenStopped);
    }

    void CThemeAnimationWidget::setCenter(QPoint pt)
    {
        impl->m_centerPos = pt;
    }

    void CThemeAnimationWidget::setEndRadius(double dRadius)
    {
        impl->m_dEndRadius = dRadius;
    }

    void CThemeAnimationWidget::setOldWindowBackground(const QImage& img)
    {
        impl->m_oldWindowBackground = img;
    }

    void CThemeAnimationWidget::setNewWindowBackground(const QImage& img)
    {
        impl->m_newWindowBackground = img;
    }

    void CThemeAnimationWidget::paintEvent(QPaintEvent* e)
    {
        QPainter painter(this);
        painter.save();
        painter.setRenderHints(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.drawImage(rect(), impl->m_oldWindowBackground);
        QPainterPath path;
        path.moveTo(impl->m_centerPos.x(), impl->m_centerPos.y());
        path.addEllipse(QPointF(impl->m_centerPos.x(), impl->m_centerPos.y()), m_radius, m_radius);
        painter.setClipPath(path);
        painter.drawImage(rect(), impl->m_newWindowBackground);
        painter.restore();
    }

    double CThemeAnimationWidget::radius()
    {
        return m_radius;
    }

    void CThemeAnimationWidget::setRadius(double dValue)
    {
        m_radius = dValue;
    }

}