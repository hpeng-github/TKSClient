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

    void CIconButton::paintEvent(QPaintEvent* e)
    {
        QPainter painter(this);

        // 根据按钮状态设置背景颜色
        if (nullptr != m_p4StatusColor)
        {
            painter.fillRect(rect(), getStatusColor());
        }

        // 加载SVG文件
        QSvgRenderer renderer(TK_IMAGENAME(m_eImage));

        // 设置绘制参数
        r_int32 nWidth = rect().width();
        r_int32 nHight = rect().height();
        r_int32 nTop = m_nMargin - (nWidth - nHight) / 2;
        r_int32 nIconSize = nWidth - 2 * m_nMargin;
        nIconSize = qMin(nIconSize, rect().width());

        QRect rtIcon(0, 0, nIconSize, nIconSize);
        QRectF bounds = renderer.viewBoxF();
        float dScale = qMin(nIconSize / bounds.width(), nIconSize / bounds.height());
        painter.setRenderHint(QPainter::Antialiasing);

        if (!text().isEmpty())
        {
            // 绘制SVG图标
            renderer.render(&painter, QRectF(m_nMargin, nTop * 0.5, bounds.width() * dScale, bounds.height() * dScale));

            // 绘制按钮名称
            CSimpleText tx(text(), getTextColor(), m_fontKey);
            QSize txSize = tx.getSize();
            QRect rtText(((nWidth - txSize.width()) / 2), nHight - txSize.height() - 5, txSize.width(), txSize.height());
            tx.drawText(&painter, rtText, Qt::TextSingleLine | Qt::AlignHCenter | Qt::AlignVCenter, false, false);
        }
        else
        {
            renderer.render(&painter, QRectF(m_nMargin, nTop, bounds.width() * dScale, bounds.height() * dScale));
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
    }
}