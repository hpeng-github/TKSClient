#include "CColorPickerPopup.h"
#include <UiResource/CThemeManager.h>
#include <UiResource/CThemeDef.h>

#include <QtWidgets/QApplication>
#include <QtWidgets/QLineEdit>
#include <QtGui/QPainter>
#include <QtGui/QMouseEvent>
#include <QtGui/QScreen>
#include <QtCore/QTimer>

namespace tkb
{
    // ── 布局常量 ──
    static constexpr int POPUP_W       = 248;
    static constexpr int MARGIN        = 10;
    static constexpr int PRESET_LABEL_Y= 8;
    static constexpr int PRESET_Y      = 28;
    static constexpr int PRESET_COLS   = 10;
    static constexpr int PRESET_ROWS   = 6;
    static constexpr int SWATCH        = 21;   // 含 1px 边框
    static constexpr int PRESET_H      = PRESET_ROWS * SWATCH;  // 126

    static constexpr int CUSTOM_LABEL_Y= PRESET_Y + PRESET_H + 8;  // 162
    static constexpr int SV_Y          = CUSTOM_LABEL_Y + 22;      // 184
    static constexpr int SV_SIZE       = 120;
    static constexpr int HUE_W         = 20;
    static constexpr int HUE_GAP       = 8;

    static constexpr int HEX_Y         = SV_Y + SV_SIZE + 12;      // 316
    static constexpr int HEX_H         = 26;
    static constexpr int HEX_LABEL_W   = 28;
    static constexpr int HEX_INPUT_W   = 110;
    static constexpr int PREVIEW_W     = 48;

    static constexpr int TRANSP_Y      = HEX_Y + HEX_H + 8;        // 350
    static constexpr int TRANSP_H      = 26;

    // ── 预设色板 ──
    static const QColor kPresets[] = {
        // Row 1: 灰阶
        QColor(0xFF,0xFF,0xFF), QColor(0xE0,0xE0,0xE0), QColor(0xC0,0xC0,0xC0), QColor(0xA0,0xA0,0xA0),
        QColor(0x80,0x80,0x80), QColor(0x60,0x60,0x60), QColor(0x40,0x40,0x40), QColor(0x2B,0x2B,0x2B),
        QColor(0x1E,0x1E,0x1E), QColor(0x00,0x00,0x00),
        // Row 2: 红色系
        QColor(0xFF,0x80,0x80), QColor(0xFF,0x40,0x40), QColor(0xFF,0x00,0x00), QColor(0xE0,0x40,0x40),
        QColor(0xC0,0x00,0x00), QColor(0x99,0x33,0x33), QColor(0x80,0x00,0x00), QColor(0xE0,0x6C,0x75),
        QColor(0xF9,0x26,0x72), QColor(0xFF,0x79,0xC6),
        // Row 3: 橙黄色系
        QColor(0xFF,0xD7,0x00), QColor(0xFF,0xC0,0x80), QColor(0xFF,0xA0,0x40), QColor(0xFF,0x80,0x00),
        QColor(0xE6,0xDB,0x74), QColor(0xDC,0xDC,0xAA), QColor(0xFF,0xC6,0xA8), QColor(0xD1,0x9A,0x66),
        QColor(0xCC,0x78,0x32), QColor(0xF1,0xFA,0x8C),
        // Row 4: 绿色系
        QColor(0x50,0xFA,0x7B), QColor(0x98,0xC3,0x79), QColor(0x57,0xA6,0x4A), QColor(0x6A,0x99,0x55),
        QColor(0xB5,0xCE,0xA8), QColor(0xA6,0xE2,0x2E), QColor(0x00,0xFF,0x80), QColor(0x00,0x80,0x40),
        QColor(0x00,0x40,0x20), QColor(0x33,0x66,0x33),
        // Row 5: 蓝色系
        QColor(0x00,0xFF,0xFF), QColor(0x40,0xC0,0xFF), QColor(0x56,0x9C,0xD6), QColor(0x61,0xAF,0xEF),
        QColor(0x79,0xC0,0xFF), QColor(0x4E,0xC9,0xB0), QColor(0x66,0xD9,0xEF), QColor(0x88,0xC0,0xD0),
        QColor(0x00,0x80,0xFF), QColor(0x00,0x40,0x80),
        // Row 6: 紫色系
        QColor(0xFF,0x00,0xFF), QColor(0xC6,0x78,0xDD), QColor(0xBD,0x93,0xF9), QColor(0xAE,0x81,0xFF),
        QColor(0x98,0x76,0xAA), QColor(0xD2,0xA8,0xFF), QColor(0xB4,0x8E,0xAD), QColor(0x81,0xA1,0xC1),
        QColor(0x62,0x72,0xA4), QColor(0x40,0x00,0x40),
    };

    CColorPickerPopup::CColorPickerPopup(QWidget* parent)
        : QFrame(parent, Qt::Popup)
        , m_color(Qt::black)
    {
        setFrameStyle(QFrame::NoFrame);
        setAttribute(Qt::WA_StyledBackground);

        QColor bg     = TK_CLR(CLR_PopupBase);
        QColor border = TK_CLR(CLR_PopupBorder);
        setStyleSheet(QString(
            "CColorPickerPopup { background: %1; border: 1px solid %2; border-radius: 6px; }")
            .arg(bg.name(), border.name()));

        setFixedSize(POPUP_W, TRANSP_Y + TRANSP_H + MARGIN);

        m_pHexEdit = new QLineEdit(this);
        m_pHexEdit->setGeometry(MARGIN + HEX_LABEL_W, HEX_Y, HEX_INPUT_W, HEX_H);
        QColor inputBg = TK_CLR(CLR_BasicBase);
        QColor inputBorder = TK_CLR(CLR_BasicBorder);
        QColor txtColor = TK_CLR(CLR_TXT_Normal);
        m_pHexEdit->setStyleSheet(QString(
            "QLineEdit { background: %1; border: 1px solid %2; border-radius: 4px;"
            " color: %3; padding: 2px 6px; font-size: 12px; }")
            .arg(inputBg.name(), inputBorder.name(), txtColor.name()));
        connect(m_pHexEdit, &QLineEdit::textEdited, this, &CColorPickerPopup::onHexEdited);

        setCurrentColor(m_color);
    }

    CColorPickerPopup::~CColorPickerPopup() {}

    void CColorPickerPopup::setAllowTransparent(bool allow)
    {
        m_allowTransparent = allow;
        setFixedSize(POPUP_W, allow ? (TRANSP_Y + TRANSP_H + MARGIN) : (HEX_Y + HEX_H + MARGIN));
        update();
    }

    void CColorPickerPopup::setCurrentColor(const QColor& color)
    {
        m_color = color;
        if (color.isValid())
        {
            m_hue = color.hue();
            m_sat = color.saturation();
            m_val = color.value();
            if (m_hue < 0) m_hue = 0;
        }
        updateHexInput();
        update();
    }

    void CColorPickerPopup::popupAt(const QPoint& globalPos)
    {
        QPoint pos = globalPos;
        QScreen* screen = QApplication::screenAt(globalPos);
        if (!screen) screen = QApplication::primaryScreen();
        QRect screenGeo = screen->availableGeometry();

        if (pos.x() + width() > screenGeo.right())
            pos.setX(screenGeo.right() - width());
        if (pos.y() + height() > screenGeo.bottom())
            pos.setY(screenGeo.bottom() - height());
        if (pos.x() < screenGeo.left()) pos.setX(screenGeo.left());
        if (pos.y() < screenGeo.top())  pos.setY(screenGeo.top());

        move(pos);
        show();
        raise();
        activateWindow();
    }

    QRect CColorPickerPopup::presetRect() const
    {
        return QRect(MARGIN, PRESET_Y, PRESET_COLS * SWATCH, PRESET_ROWS * SWATCH);
    }

    QRect CColorPickerPopup::svRect() const
    {
        return QRect(MARGIN, SV_Y, SV_SIZE, SV_SIZE);
    }

    QRect CColorPickerPopup::hueRect() const
    {
        return QRect(MARGIN + SV_SIZE + HUE_GAP, SV_Y, HUE_W, SV_SIZE);
    }

    QRect CColorPickerPopup::hexRect() const
    {
        return QRect(MARGIN + HEX_LABEL_W + HEX_INPUT_W + 6, HEX_Y, PREVIEW_W, HEX_H);
    }

    void CColorPickerPopup::paintEvent(QPaintEvent*)
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, false);

        QColor txtColor    = TK_CLR(CLR_TXT_Normal);
        QColor labelColor  = TK_CLR(CLR_TXT_DetailsNormal);
        QColor borderColor = TK_CLR(CLR_BasicBorder);

        QFont labelFont = font();
        labelFont.setPointSize(9);
        labelFont.setBold(true);
        p.setFont(labelFont);
        p.setPen(labelColor);

        p.drawText(QRect(MARGIN, PRESET_LABEL_Y, 200, 18), Qt::AlignLeft | Qt::AlignVCenter,
                   QStringLiteral("预设颜色"));

        QRect pr = presetRect();
        for (int r = 0; r < PRESET_ROWS; ++r)
        {
            for (int c = 0; c < PRESET_COLS; ++c)
            {
                int idx = r * PRESET_COLS + c;
                int x = pr.left() + c * SWATCH;
                int y = pr.top() + r * SWATCH;
                QRect sw(x + 1, y + 1, SWATCH - 2, SWATCH - 2);
                p.fillRect(sw, kPresets[idx]);
                p.setPen(QPen(borderColor, 1));
                p.setBrush(Qt::NoBrush);
                p.drawRect(sw.adjusted(0, 0, -1, -1));
            }
        }

        p.drawText(QRect(MARGIN, CUSTOM_LABEL_Y, 200, 18), Qt::AlignLeft | Qt::AlignVCenter,
                   QStringLiteral("自定义颜色"));

        drawSVSquare(p, svRect());
        drawHueBar(p, hueRect());

        QFont hexFont = font();
        hexFont.setPointSize(10);
        p.setFont(hexFont);
        p.setPen(txtColor);
        p.drawText(QRect(MARGIN, HEX_Y, HEX_LABEL_W, HEX_H),
                   Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("Hex:"));

        QRect previewRect = hexRect();
        if (m_color.isValid())
            p.fillRect(previewRect, m_color);
        else
        {
            p.fillRect(previewRect, TK_CLR(CLR_BasicBase));
            p.setPen(QPen(txtColor, 1));
            p.drawLine(previewRect.topLeft(), previewRect.bottomRight());
        }
        p.setPen(QPen(borderColor, 1));
        p.setBrush(Qt::NoBrush);
        p.drawRect(previewRect.adjusted(0, 0, -1, -1));

        if (m_allowTransparent)
        {
            QRect btnRect(MARGIN, TRANSP_Y, width() - 2 * MARGIN, TRANSP_H);
            p.fillRect(btnRect, TK_CLR(CLR_BasicBase));
            p.setPen(QPen(borderColor, 1));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(btnRect.adjusted(0, 0, -1, -1), 4, 4);
            p.setPen(txtColor);
            QFont btnFont = font();
            btnFont.setPointSize(10);
            p.setFont(btnFont);
            p.drawText(btnRect, Qt::AlignCenter, QStringLiteral("无背景色 (透明)"));
        }
    }

    void CColorPickerPopup::drawSVSquare(QPainter& p, const QRect& rect)
    {
        QColor pureHue = QColor::fromHsv(m_hue, 255, 255);
        QLinearGradient hGrad(rect.left(), rect.top(), rect.right(), rect.top());
        hGrad.setColorAt(0, Qt::white);
        hGrad.setColorAt(1, pureHue);
        p.fillRect(rect, hGrad);

        QLinearGradient vGrad(rect.left(), rect.top(), rect.left(), rect.bottom());
        vGrad.setColorAt(0, QColor(0, 0, 0, 0));
        vGrad.setColorAt(1, QColor(0, 0, 0, 255));
        p.fillRect(rect, vGrad);

        int sx = rect.left() + (m_sat * rect.width() / 255);
        int sy = rect.top() + ((255 - m_val) * rect.height() / 255);
        p.setPen(QPen(Qt::white, 2));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(QPoint(sx, sy), 5, 5);
        p.setPen(QPen(Qt::black, 1));
        p.drawEllipse(QPoint(sx, sy), 5, 5);

        p.setPen(QPen(TK_CLR(CLR_BasicBorder), 1));
        p.setBrush(Qt::NoBrush);
        p.drawRect(rect.adjusted(0, 0, -1, -1));
    }

    void CColorPickerPopup::drawHueBar(QPainter& p, const QRect& rect)
    {
        QLinearGradient grad(rect.left(), rect.top(), rect.left(), rect.bottom());
        for (int i = 0; i <= 6; ++i)
            grad.setColorAt(i / 6.0, QColor::fromHsv(i * 60, 255, 255));
        p.fillRect(rect, grad);

        int hy = rect.top() + (m_hue * rect.height() / 360);
        p.setPen(QPen(Qt::white, 2));
        p.drawLine(rect.left() - 2, hy, rect.right() + 2, hy);
        p.setPen(QPen(Qt::black, 1));
        p.drawLine(rect.left() - 2, hy, rect.right() + 2, hy);

        p.setPen(QPen(TK_CLR(CLR_BasicBorder), 1));
        p.setBrush(Qt::NoBrush);
        p.drawRect(rect.adjusted(0, 0, -1, -1));
    }

    void CColorPickerPopup::mousePressEvent(QMouseEvent* e)
    {
        QPoint pos = e->pos();
        if (svRect().contains(pos))      { m_draggingSV = true;  handleSVPress(pos);  return; }
        if (hueRect().contains(pos))     { m_draggingHue = true; handleHuePress(pos); return; }

        QRect pr = presetRect();
        if (pr.contains(pos))
        {
            int c = (pos.x() - pr.left()) / SWATCH;
            int r = (pos.y() - pr.top()) / SWATCH;
            int idx = r * PRESET_COLS + c;
            if (idx >= 0 && idx < (int)(sizeof(kPresets) / sizeof(kPresets[0])))
                onPresetClicked(kPresets[idx]);
            return;
        }

        if (m_allowTransparent)
        {
            QRect btnRect(MARGIN, TRANSP_Y, width() - 2 * MARGIN, TRANSP_H);
            if (btnRect.contains(pos)) { onTransparentClicked(); return; }
        }

        if (!rect().contains(pos)) close();
    }

    void CColorPickerPopup::mouseMoveEvent(QMouseEvent* e)
    {
        QPoint pos = e->pos();
        if (m_draggingSV)  handleSVPress(pos);
        else if (m_draggingHue) handleHuePress(pos);
    }

    void CColorPickerPopup::mouseReleaseEvent(QMouseEvent*)
    {
        m_draggingSV = false;
        m_draggingHue = false;
    }

    void CColorPickerPopup::keyPressEvent(QKeyEvent* e)
    {
        if (e->key() == Qt::Key_Escape) close();
    }

    void CColorPickerPopup::focusOutEvent(QFocusEvent*)
    {
        QTimer::singleShot(100, this, [this]() { close(); });
    }

    void CColorPickerPopup::handleSVPress(const QPoint& pos)
    {
        QRect r = svRect();
        int sx = qBound(0, pos.x() - r.left(), r.width() - 1);
        int sy = qBound(0, pos.y() - r.top(), r.height() - 1);
        m_sat = sx * 255 / r.width();
        m_val = 255 - (sy * 255 / r.height());
        updateColorFromHSV();
    }

    void CColorPickerPopup::handleHuePress(const QPoint& pos)
    {
        QRect r = hueRect();
        int hy = qBound(0, pos.y() - r.top(), r.height() - 1);
        m_hue = hy * 360 / r.height();
        updateColorFromHSV();
    }

    void CColorPickerPopup::updateColorFromHSV()
    {
        m_color = QColor::fromHsv(qBound(0, m_hue, 359),
                                  qBound(0, m_sat, 255),
                                  qBound(0, m_val, 255));
        updateHexInput();
        update();
        emit colorSelected(m_color);
    }

    void CColorPickerPopup::updateHexInput()
    {
        if (m_pHexEdit)
            m_pHexEdit->setText(m_color.isValid() ? m_color.name().toUpper() : QString());
    }

    void CColorPickerPopup::onPresetClicked(const QColor& c)
    {
        m_color = c;
        m_hue = c.hue(); if (m_hue < 0) m_hue = 0;
        m_sat = c.saturation();
        m_val = c.value();
        updateHexInput();
        update();
        emit colorSelected(c);
        close();
    }

    void CColorPickerPopup::onHexEdited(const QString& text)
    {
        QString t = text.trimmed();
        if (t.startsWith('#')) t = t.mid(1);
        if (t.length() == 3)
            t = QString("%1%2%3%4%5%6").arg(t[0],t[0],t[1],t[1],t[2],t[2]);
        if (t.length() == 6)
        {
            QColor c("#" + t);
            if (c.isValid())
            {
                m_color = c;
                m_hue = c.hue(); if (m_hue < 0) m_hue = 0;
                m_sat = c.saturation();
                m_val = c.value();
                update();
                emit colorSelected(c);
            }
        }
    }

    void CColorPickerPopup::onTransparentClicked()
    {
        emit transparentSelected();
        close();
    }
}
