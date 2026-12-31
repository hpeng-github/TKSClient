/****************************************************************************
 *  @brief   通用复选框 Delegate — 复刻 CCheckBox 动画的 QStyledItemDelegate
 *  @author  hxp
 *  @date    2026.12.10
 ****************************************************************************/

#include "CCheckBoxDelegate.h"

#include <UiResource/CThemeDef.h>
#include <UiResource/CThemeManager.h>

#include <QtWidgets/qabstractitemview.h>
#include <QtGui/qpainter.h>
#include <QtGui/qpainterpath.h>
#include <QtGui/qevent.h>
#include <QtCore/qvariantanimation.h>
#include <QtCore/qeasingcurve.h>

namespace tkb
{
    // ── 与 CCheckBox 完全一致的视觉参数 ──
    static constexpr int c_nIndicatorSize = 18;   // 指示器尺寸
    static constexpr int c_nAnimDuration  = 180;  // 动画时长(ms)

    // 颜色线性插值
    static QColor lerpColor(const QColor& from, const QColor& to, qreal t)
    {
        return QColor(
            qRound(from.red()   + (to.red()   - from.red())   * t),
            qRound(from.green() + (to.green() - from.green()) * t),
            qRound(from.blue()  + (to.blue()  - from.blue())  * t));
    }

    // ════════════════════════════════════════════════════════════════════════
    CCheckBoxDelegate::CCheckBoxDelegate(QAbstractItemView* pParent)
        : QStyledItemDelegate(pParent)
        , m_pView(pParent)
        , m_anims()
        , m_progress()
        , m_checkedRows()
        , m_callback()
    {
    }

    CCheckBoxDelegate::~CCheckBoxDelegate()
    {
        qDeleteAll(m_anims);
    }

    // ── 状态查询 ──

    bool CCheckBoxDelegate::isChecked(int row) const
    {
        return m_checkedRows.contains(row);
    }

    QList<int> CCheckBoxDelegate::checkedRows() const
    {
        return m_checkedRows.values();
    }

    // ── 状态管理 ──

    void CCheckBoxDelegate::clearAll()
    {
        // 先取出再清 hash，避免动画 destroyed 回调修改正在遍历的容器
        auto anims = m_anims;
        m_anims.clear();
        m_progress.clear();
        m_checkedRows.clear();
        qDeleteAll(anims);
    }

    void CCheckBoxDelegate::setRowChecked(int row, bool checked)
    {
        if (checked)
            m_checkedRows.insert(row);
        else
            m_checkedRows.remove(row);
        startAnimation(row, checked);
    }

    void CCheckBoxDelegate::setCheckChangeCallback(const CheckBoxChangeCallback& cb)
    {
        m_callback = cb;
    }

    // ── 内部：动画管理 ──

    qreal CCheckBoxDelegate::progress(int row) const
    {
        auto it = m_progress.find(row);
        return it != m_progress.end() ? it.value() : 0.0;
    }

    void CCheckBoxDelegate::cleanupAnimation(int row)
    {
        m_anims.remove(row);
        m_progress.remove(row);
    }

    void CCheckBoxDelegate::startAnimation(int row, bool bChecked)
    {
        if (!m_anims.contains(row))
        {
            auto* pAnim = new QVariantAnimation(this);
            pAnim->setDuration(c_nAnimDuration);
            pAnim->setEasingCurve(QEasingCurve::OutCubic);
            connect(pAnim, &QVariantAnimation::valueChanged, this, [this, row](const QVariant& v) {
                m_progress[row] = v.toReal();
                if (m_pView && m_pView->viewport())
                    m_pView->viewport()->update();
            });
            connect(pAnim, &QVariantAnimation::finished, this, [this, row]() {
                // 动画结束后若 progress 为 0 则清理
                if (qFuzzyIsNull(progress(row)))
                    cleanupAnimation(row);
            });
            m_anims[row] = pAnim;
        }

        auto* pAnim = m_anims[row];
        pAnim->stop();
        pAnim->setStartValue(progress(row));
        pAnim->setEndValue(bChecked ? 1.0 : 0.0);
        pAnim->start();
    }

    // ── paint：复刻 CCheckBox::paintEvent ──

    void CCheckBoxDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option,
                                  const QModelIndex& index) const
    {
        // 1. 行背景（选中 / hover）
        if (option.state & QStyle::State_Selected)
            painter->fillRect(option.rect, TK_CLR(CLR_Nav_Selected));
        else if (option.state & QStyle::State_MouseOver)
            painter->fillRect(option.rect, TK_CLR(CLR_Button_Hover));

        painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

        // 2. 指示器居中于 cell
        const int nX = option.rect.left() + (option.rect.width()  - c_nIndicatorSize) / 2;
        const int nY = option.rect.top()  + (option.rect.height() - c_nIndicatorSize) / 2;
        const QRectF rcIndicator(nX + 0.5, nY + 0.5, c_nIndicatorSize - 1, c_nIndicatorSize - 1);

        const QColor clrPrimary = TK_CLR(CLR_PrimaryNormal);
        const qreal  dProgress  = qBound(0.0, progress(index.row()), 1.0);

        // 3. 边框 & 填充色随进度插值
        QColor clrBorder = lerpColor(QColor(0x94, 0xA3, 0xB8), clrPrimary, dProgress);
        QColor clrFill   = lerpColor(QColor(0xFF, 0xFF, 0xFF), clrPrimary, dProgress);

        // hover 且未选中时，边框高亮
        if ((option.state & QStyle::State_MouseOver) && dProgress <= 0.0)
            clrBorder = clrPrimary;

        painter->setPen(QPen(clrBorder, 1));
        painter->setBrush(clrFill);
        painter->drawRoundedRect(rcIndicator, 4, 4);

        // 4. 对勾：分两段描绘（先竖再提），几何按指示器等比计算
        if (dProgress > 0.0)
        {
            const qreal dSize = rcIndicator.width();
            const QPointF ptStart (rcIndicator.left() + dSize * 0.25, rcIndicator.top() + dSize * 0.53);
            const QPointF ptCorner(rcIndicator.left() + dSize * 0.43, rcIndicator.top() + dSize * 0.70);
            const QPointF ptEnd   (rcIndicator.left() + dSize * 0.75, rcIndicator.top() + dSize * 0.31);

            const qreal dDown = qBound(0.0, dProgress / 0.45, 1.0);
            const qreal dUp   = qBound(0.0, (dProgress - 0.45) / 0.55, 1.0);

            QPainterPath path;
            path.moveTo(ptStart);
            path.lineTo(ptStart + (ptCorner - ptStart) * dDown);
            if (dUp > 0.0)
                path.lineTo(ptCorner + (ptEnd - ptCorner) * dUp);

            painter->setOpacity(dProgress);
            painter->setPen(QPen(QColor(0xFF, 0xFF, 0xFF), 2.0,
                                 Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            painter->setBrush(Qt::NoBrush);
            painter->drawPath(path);
            painter->setOpacity(1.0);
        }
    }

    // ── editorEvent：点击切换勾选 ──

    bool CCheckBoxDelegate::editorEvent(QEvent* event, QAbstractItemModel* model,
                                        const QStyleOptionViewItem& option,
                                        const QModelIndex& index)
    {
        if (event->type() == QEvent::MouseButtonRelease)
        {
            const int row = index.row();

            // 点击在指示器范围内才切换
            const int nX = option.rect.left() + (option.rect.width()  - c_nIndicatorSize) / 2;
            const int nY = option.rect.top()  + (option.rect.height() - c_nIndicatorSize) / 2;
            const QRect rcIndicator(nX, nY, c_nIndicatorSize, c_nIndicatorSize);

            auto* pMouseEvent = static_cast<QMouseEvent*>(event);
            if (rcIndicator.contains(pMouseEvent->pos()))
            {
                const bool bNewChecked = !isChecked(row);
                if (bNewChecked)
                    m_checkedRows.insert(row);
                else
                    m_checkedRows.remove(row);

                startAnimation(row, bNewChecked);

                if (m_callback)
                    m_callback(row, bNewChecked);

                return true;  // 事件已处理
            }
        }
        return QStyledItemDelegate::editorEvent(event, model, option, index);
    }
}
