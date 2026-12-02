#ifndef __TKB_LIBRARY_BASEWIDGET_CCHECKBOX_H__
#define __TKB_LIBRARY_BASEWIDGET_CCHECKBOX_H__

#include <QtWidgets/QCheckBox>
#include <UiEvent/CEventWidgetT.h>
#include <utils_ui/commonStruct.h>
#include <UiResource/IUiResourceHandler.h>

QT_BEGIN_NAMESPACE
class QVariantAnimation;
QT_END_NAMESPACE

namespace tkb
{
    using CheckChangeCallback = boost::function<void(bool)>;

    class DLL_TRANS_BASEWIDGET CCheckBox : public CEventWidgetT<QCheckBox>, public IUiResourceHandler
    {
        Q_OBJECT
    public:
        CCheckBox(r_int32 nID, QWidget* parent = nullptr);
        CCheckBox(r_int32 nID, const QString& qsText, QWidget* parent = nullptr);
        virtual ~CCheckBox();

        void setFontKey(EThemeFont eThemeFont);
        void setTextColorKey(EThemeColor eThemeColor);
        void setTextColor(const QColor& color);
        void setCheckChangeCallbackFunc(const CheckChangeCallback& cb);

    protected Q_SLOTS:
        void slotToggled(bool bChecked);

    protected:
        void paintEvent(QPaintEvent* e) override;
        QSize sizeHint() const override;
        bool hitButton(const QPoint& pos) const override;

        void scaleChanged();
        void themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd);
        void resetStyleSheet();
        void initAnimation();

        const r_int32                c_nID;
        EThemeFont               m_fontKey;
        EThemeColor              m_textColorKey;
        QColor                   m_textColor;   // 显式文字颜色，无效时使用主题色
        CheckChangeCallback      m_callback;

        QVariantAnimation*       m_pAnim;        // 勾选动画
        qreal                    m_dProgress;    // 动画进度：0 未选中，1 选中
    };

}

#endif
