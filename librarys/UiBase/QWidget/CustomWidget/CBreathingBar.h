#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CBREATHINGBAR_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CBREATHINGBAR_H__

#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE
class QTimer;
QT_END_NAMESPACE

namespace tkb
{
    /**
     * @brief 呼吸条：极细的渐隐线条，透明度按正弦曲线平滑呼吸
     */
    class DLL_TRANS_CUSTOMWIDGET CBreathingBar : public QWidget
    {
    public:
        CBreathingBar(QWidget* parent = nullptr);
        virtual ~CBreathingBar();

        void setBarSize(r_int32 nWidth, r_int32 nHeight);

    protected:
        void paintEvent(QPaintEvent* e) override;
        void showEvent(QShowEvent* e) override;
        void hideEvent(QHideEvent* e) override;

    private:
        void initAnimation();

        QTimer*                             m_pTimer;
        double                              m_dPhase;       // 呼吸相位
    };
}

#endif
