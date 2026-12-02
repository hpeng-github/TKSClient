/****************************************************************************
 *  @brief  ：主题切换动画
 *  @author  hxp
 *  @date   : 2025.03.06
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKB_LIBRARY_CUSTOMWIDGET_COMPONENT_CTHEMEANIMATIONWIDGET_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_COMPONENT_CTHEMEANIMATIONWIDGET_H__

#include <QWidget/BaseWidget/CWidget.h>

namespace tkb
{
    TK_CLS_PTR_DECL(CThemeAnimationWidgetPrivate);

    class CThemeAnimationWidget : public CWidget
    {
        Q_OBJECT
        Q_PROPERTY(double radius READ radius WRITE setRadius)
        TK_CLS_IMPL_DECL(CThemeAnimationWidgetPrivate, CWidget);

    public:
        explicit CThemeAnimationWidget(QWidget* parent);
        virtual ~CThemeAnimationWidget();

        void startAnimation(r_int32 nMsec);

        void setCenter(QPoint pt);
        void setEndRadius(double dRadius);
        void setOldWindowBackground(const QImage& img);
        void setNewWindowBackground(const QImage& img);

    Q_SIGNALS:
        Q_SIGNAL void sigAnimationFinished();

    protected:
        virtual void paintEvent(QPaintEvent* e) override;

        double radius();
        void setRadius(double dValue);

    private:
        double                              m_radius;
    };
}
#endif // __TKB_LIBRARY_CUSTOMWIDGET_COMPONENT_CTHEMEANIMATIONWIDGET_H__