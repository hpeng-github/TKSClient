#include "CActionDelegate.h"

#include <UiResource/CThemeDef.h>
#include <UiResource/CThemeManager.h>

#include <QtGui/qpainter.h>
#include <QtGui/qevent.h>
#include <QtWidgets/qapplication.h>

namespace tkb
{
    CActionDelegate::CActionDelegate(QObject* parent)
        : QStyledItemDelegate(parent)
        , m_iconSize(16)
        , m_spacing(8)
        , m_btnHitSize(24)
    {
    }

    CActionDelegate::~CActionDelegate() {}

    void CActionDelegate::addButton(IconFunc iconFunc, ClickFunc clickFunc)
    {
        m_buttons.push_back({ std::move(iconFunc), std::move(clickFunc) });
    }

    std::vector<int> CActionDelegate::calcButtonX(const QRect& cellRect) const
    {
        std::vector<int> xs;
        int nCount = static_cast<int>(m_buttons.size());
        if (nCount == 0)
            return xs;

        int totalW = nCount * m_iconSize + (nCount - 1) * m_spacing;
        int startX = cellRect.left() + (cellRect.width() - totalW) / 2;

        xs.reserve(nCount);
        for (int i = 0; i < nCount; ++i)
            xs.push_back(startX + i * (m_iconSize + m_spacing));
        return xs;
    }

    int CActionDelegate::hitTest(const QPoint& pos, const QRect& cellRect) const
    {
        auto xs = calcButtonX(cellRect);
        for (size_t i = 0; i < xs.size(); ++i)
        {
            QRect hitRect(xs[i] - (m_btnHitSize - m_iconSize) / 2,
                          cellRect.center().y() - m_btnHitSize / 2,
                          m_btnHitSize, m_btnHitSize);
            if (hitRect.contains(pos))
                return static_cast<int>(i);
        }
        return -1;
    }

    void CActionDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option,
                                const QModelIndex& index) const
    {
        painter->save();
        painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

        // 1. 行背景 (选中 / hover)
        if (option.state & QStyle::State_Selected)
            painter->fillRect(option.rect, TK_CLR(CLR_Nav_Selected));
        else if (option.state & QStyle::State_MouseOver)
            painter->fillRect(option.rect, TK_CLR(CLR_Button_Hover));

        // 2. 绘制各按钮图标 (透明背景)
        int row = index.row();
        auto xs = calcButtonX(option.rect);
        int iconY = option.rect.center().y() - m_iconSize / 2;

        for (size_t i = 0; i < m_buttons.size() && i < xs.size(); ++i)
        {
            QIcon icon = m_buttons[i].iconFunc(row);
            if (icon.isNull())
                continue;

            QRect iconRect(xs[i], iconY, m_iconSize, m_iconSize);
            QIcon::Mode mode = QIcon::Normal;
            if (option.state & QStyle::State_MouseOver)
            {
                // 检测鼠标是否在此按钮上
                int hitIdx = hitTest(option.widget ? option.widget->mapFromGlobal(QCursor::pos()) : QPoint(-1, -1), option.rect);
                if (static_cast<int>(i) == hitIdx)
                    mode = QIcon::Active;
            }
            icon.paint(painter, iconRect, Qt::AlignCenter, mode);
        }

        painter->restore();
    }

    bool CActionDelegate::editorEvent(QEvent* event, QAbstractItemModel* model,
                                      const QStyleOptionViewItem& option,
                                      const QModelIndex& index)
    {
        if (event->type() == QEvent::MouseButtonRelease)
        {
            QMouseEvent* me = static_cast<QMouseEvent*>(event);
            int btnIdx = hitTest(me->pos(), option.rect);
            if (btnIdx >= 0 && btnIdx < static_cast<int>(m_buttons.size()))
            {
                if (m_buttons[btnIdx].clickFunc)
                    m_buttons[btnIdx].clickFunc(index.row());
                return true;
            }
        }
        return QStyledItemDelegate::editorEvent(event, model, option, index);
    }

    QSize CActionDelegate::sizeHint(const QStyleOptionViewItem& option,
                                    const QModelIndex& index) const
    {
        int nCount = static_cast<int>(m_buttons.size());
        int w = nCount * m_iconSize + (nCount > 1 ? (nCount - 1) * m_spacing : 0) + 16;
        return QSize(w, option.rect.height());
    }
}
