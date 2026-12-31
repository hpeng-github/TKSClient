#include "CIconButton.h"
#include <UiResource/CThemeManager.h>

namespace tkb
{
    /************************************************************************/
    /* class CIconButton                                                 */
    /************************************************************************/
    CIconButton::CIconButton(r_int32 nID, EThemeImage eImage, const QString& qsName, QWidget* parent /*= nullptr*/)
        : CPushButton(nID, parent)
    {
        m_nMargin = qsName.isEmpty() ? 9 : 16;
        m_eImage = eImage;
        setText(qsName);
        init();
    }

    CIconButton::~CIconButton()
    {
      
    }

    void CIconButton::setImage(EThemeImage eImage)
    {
        m_eImage = eImage;
    }

    void CIconButton::setIconMargin(r_int32 nMargin)
    {
        m_nMargin = nMargin;
    }

    void CIconButton::setIconColor(EThemeColor eColor)
    {
        m_eIconColor = eColor;
        update();
    }

    void CIconButton::paintEvent(QPaintEvent* e)
    {
        QPainter painter(this);

        // 根据按钮状态设置背景颜色
        if (nullptr != m_p4StatusColor)
        {
            painter.fillRect(rect(), getStatusColor());
        }

        // 加载SVG文件（动态着色，按图标指定色）
        const QPixmap* pix = TK_SVG_PIXMAP(TK_IMAGENAME(m_eImage), m_eIconColor);
        if (!pix || pix->isNull())
            return;

        // 设置绘制参数
        r_int32 nWidth = rect().width();
        r_int32 nHight = rect().height();
        r_int32 nTop = m_nMargin - (nWidth - nHight) / 2;
        r_int32 nIconSize = nWidth - 2 * m_nMargin;
        nIconSize = qMin(nIconSize, rect().width());

        QRect rtIcon(0, 0, nIconSize, nIconSize);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);

        if (!text().isEmpty())
        {
            // 绘制SVG图标
            painter.drawPixmap(QRectF(m_nMargin, nTop * 0.5, nIconSize, nIconSize), *pix, pix->rect());

            // 绘制按钮名称
            CSimpleText tx(text(), getTextColor(), m_fontKey);
            QSize txSize = tx.getSize();
            QRect rtText(((nWidth - txSize.width()) / 2), nHight - txSize.height() - 5, txSize.width(), txSize.height());
            tx.drawText(&painter, rtText, Qt::TextSingleLine | Qt::AlignHCenter | Qt::AlignVCenter, false, false);
        }
        else
        {
            painter.drawPixmap(QRectF(m_nMargin, nTop, nIconSize, nIconSize), *pix, pix->rect());
        }

        // 绘制三角符号
        /*if (TPS_CHECKED == m_eStatus)
        {
            QPoint points[3] = {
                QPoint((rect().width()) / 2 + 6, rect().height() + 28),
                QPoint((rect().width() / 2) - 8, rect().height() + 43),
                QPoint((rect().width() / 2) + 22, rect().height() + 43)
            };

            painter.setBrush(Qt::white);
            painter.setPen(Qt::NoPen);
            painter.drawPolygon(points, 3);
        }*/
    }

    void CIconButton::drawIcon(QPaintEvent* e)
    {

    }

    void CIconButton::drawText(QPaintEvent* e)
    {

    }

    void CIconButton::init()
    {
        m_p4StatusColor = nullptr;
        m_eIconColor = CLR_TXT_Normal;
    }
}