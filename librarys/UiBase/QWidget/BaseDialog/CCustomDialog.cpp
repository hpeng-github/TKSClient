#include "CCustomDialog.h"
#include <UiResource/CImage.h>
#include <UiResource/CThemeManager.h>

namespace tkb
{
    /************************************************************************/
    /* class CCustomDialog                                                  */
    /************************************************************************/
    CCustomDialog::CCustomDialog(
        r_int32 nBorderMargin, 
        r_int32 nTitleHeight,
        const char* szImageFile,
        r_int32 nSrcImageX1,
        r_int32 nSrcImageX2,
        r_int32 nSrcImageY1,
        r_int32 nSrcImageY2,
        QWidget* parent /*= nullptr */
    )
        : IBaseDialog("", "", parent, Qt::Dialog | Qt::Popup | Qt::FramelessWindowHint)
        , m_backgroundColor(Qt::transparent)
        , m_borderColor(QColor(0xD8, 0xDE, 0xE8))
        , m_imagePosition(POS_FULL)    // 默认全屏
        , m_nImageSize(-1)
        , m_bBorderVisible(true)
    {
        setAttribute(Qt::WA_DeleteOnClose, false);
        setAttribute(Qt::WA_TranslucentBackground);
        setFocusPolicy(Qt::StrongFocus);

        // 默认从主题取边框色
        const QColor* pClr = TK_COLOR(CLR_Dialog_Border);
        if (pClr) m_borderColor = *pClr;

        m_pBackImg = new CJiuGongImage(szImageFile, nSrcImageX1, nSrcImageX2, nSrcImageY1, nSrcImageY2);
    }

    CCustomDialog::~CCustomDialog()
    {

    }

    void CCustomDialog::setBackgroundColor(const QColor& color)
    {
        if (m_backgroundColor != color)
        {
            m_backgroundColor = color;
            m_cachePixmap = QPixmap();  // 失效缓存，强制下次 paintEvent 重建
            update();
        }
    }

    void CCustomDialog::setImageRegion(EImagePosition position, r_int32 nSize)
    {
        if (m_imagePosition != position || m_nImageSize != nSize)
        {
            m_imagePosition = position;
            m_nImageSize = nSize;
            update();
        }
    }

    void CCustomDialog::setBorderVisible(bool bVisible)
    {
        if (m_bBorderVisible != bVisible)
        {
            m_bBorderVisible = bVisible;
            m_cachePixmap = QPixmap();  // 失效缓存，强制下次 paintEvent 重建
            update();
        }
    }

    void CCustomDialog::setBorderColor(const QColor& color)
    {
        if (m_borderColor != color)
        {
            m_borderColor = color;
            m_cachePixmap = QPixmap();
            update();
        }
    }

    void CCustomDialog::paintEvent(QPaintEvent* e)
    {
        // 缓存按设备像素比创建，否则高 DPI 下整张缓存被放大，圆角/边框会发虚、有锯齿
        const qreal dpr = devicePixelRatioF();
        const QSize cacheSize(qRound(width() * dpr), qRound(height() * dpr));

        // 尺寸或缩放变化时重建缓存
        if (m_cachePixmap.size() != cacheSize)
        {
            m_cachePixmap = QPixmap(cacheSize);
            m_cachePixmap.setDevicePixelRatio(dpr);
            m_cachePixmap.fill(Qt::transparent);

            QPainter cachePainter(&m_cachePixmap);
            cachePainter.setRenderHint(QPainter::Antialiasing);
            cachePainter.setRenderHint(QPainter::SmoothPixmapTransform);

            // 圆角区域裁剪
            QRectF contentRect = QRectF(0.5, 0.5, width() - 1, height() - 1);
            QPainterPath clipPath;
            clipPath.addRoundedRect(contentRect, 12, 12);
            cachePainter.setClipPath(clipPath);

            // 绘制背景色 (纯色, 不渐变)
            if (m_backgroundColor.alpha() > 0)
            {
                cachePainter.fillRect(rect(), m_backgroundColor);
            }

            // 绘制九宫格图片
            if (nullptr != m_pBackImg)
            {
                QRect imageRect;

                switch (m_imagePosition)
                {
                case POS_TOP:
                    imageRect = QRect(0, 0, width(), qMin(m_nImageSize, height()));
                    break;

                case POS_BOTTOM:
                    imageRect = QRect(0, height() - qMin(m_nImageSize, height()), width(), qMin(m_nImageSize, height()));
                    break;

                case POS_LEFT:
                    imageRect = QRect(0, 0, qMin(m_nImageSize, width()), height());
                    break;

                case POS_RIGHT:
                    imageRect = QRect(width() - qMin(m_nImageSize, width()), 0, qMin(m_nImageSize, width()), height());
                    break;

                case POS_FULL:
                default:
                    imageRect = rect();
                    break;
                }

                m_pBackImg->drawImage(&cachePainter, imageRect);
            }

            // 绘制边框（取消裁剪，沿圆角描边）
            if (m_bBorderVisible)
            {
                cachePainter.setClipping(false);
                QPen pen(m_borderColor, 1);
                pen.setCosmetic(true);
                cachePainter.setPen(pen);
                cachePainter.setBrush(Qt::NoBrush);
                cachePainter.drawRoundedRect(contentRect, 12, 12);
            }
        }

        // 直接绘制缓存
        QPainter painter(this);
        painter.drawPixmap(0, 0, m_cachePixmap);
    }

}