#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CCOLORPICKERPOPUP_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CCOLORPICKERPOPUP_H__

#include <QtWidgets/QFrame>
#include <QtGui/QColor>

class QLineEdit;

namespace tkb
{
    /// 自定义颜色选择器弹出面板 — 与系统 Fluent Design 风格统一
    /// 包含预设色板 + HSV 拾色器 + Hex 输入 + 透明选项
    /// 作为基础控件放在 CustomWidget 库中, 供全局复用
    class DLL_TRANS_CUSTOMWIDGET CColorPickerPopup : public QFrame
    {
        Q_OBJECT
    public:
        CColorPickerPopup(QWidget* parent = nullptr);
        ~CColorPickerPopup();

        /// 设置当前颜色
        void setCurrentColor(const QColor& color);
        QColor currentColor() const { return m_color; }

        /// 在指定全局位置弹出（自动调整不超出屏幕）
        void popupAt(const QPoint& globalPos);

        /// 是否允许选择透明（背景色场景）
        void setAllowTransparent(bool allow);
        bool allowTransparent() const { return m_allowTransparent; }

    signals:
        void colorSelected(const QColor& color);
        void transparentSelected();

    protected:
        void paintEvent(QPaintEvent* e) override;
        void mousePressEvent(QMouseEvent* e) override;
        void mouseMoveEvent(QMouseEvent* e) override;
        void mouseReleaseEvent(QMouseEvent* e) override;
        void keyPressEvent(QKeyEvent* e) override;
        void focusOutEvent(QFocusEvent* e) override;

    private:
        void updateColorFromHSV();
        void updateHexInput();
        void drawSVSquare(QPainter& p, const QRect& rect);
        void drawHueBar(QPainter& p, const QRect& rect);

        void onPresetClicked(const QColor& c);
        void onHexEdited(const QString& text);
        void onTransparentClicked();

        void handleSVPress(const QPoint& pos);
        void handleHuePress(const QPoint& pos);

        QRect svRect() const;
        QRect hueRect() const;
        QRect presetRect() const;
        QRect hexRect() const;

        QColor m_color;
        int    m_hue = 0;
        int    m_sat = 0;
        int    m_val = 255;
        bool   m_allowTransparent = false;
        bool   m_draggingSV = false;
        bool   m_draggingHue = false;

        QLineEdit* m_pHexEdit = nullptr;

        static constexpr int PRESET_COLS = 10;
        static constexpr int PRESET_ROWS = 6;
        static constexpr int SWATCH_SIZE = 21;
    };
}

#endif // __TKB_LIBRARY_CUSTOMWIDGET_CCOLORPICKERPOPUP_H__
