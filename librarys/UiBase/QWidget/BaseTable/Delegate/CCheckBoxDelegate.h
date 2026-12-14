/****************************************************************************
 *  @brief   通用复选框 Delegate（QStyledItemDelegate）
 *           复刻 CCheckBox 的 18×18 圆角动画，适用于任意 QTableWidget/QTableView。
 *           无需 Q_OBJECT，通过回调通知勾选状态变化。
 *
 *  @author  hxp
 *  @date    2026.12.10
 ****************************************************************************/

#ifndef __TKB_LIBRARY_BASETABLE_DELEGATE_CCHECKBOXDELEGATE_H__
#define __TKB_LIBRARY_BASETABLE_DELEGATE_CCHECKBOXDELEGATE_H__

#include <QtWidgets/qstyleditemdelegate.h>
#include <QHash>
#include <QSet>
#include <QList>
#include <functional>

class QVariantAnimation;

namespace tkb
{
    using CheckBoxChangeCallback = std::function<void(int row, bool checked)>;

    class DLL_TRANS_BASETABLE CCheckBoxDelegate : public QStyledItemDelegate
    {
    public:
        /// @param pParent 关联的视图（QTableView/QTableWidget），用于动画时刷新 viewport
        CCheckBoxDelegate(QAbstractItemView* pParent);
        virtual ~CCheckBoxDelegate();

        // ── QStyledItemDelegate override ──
        void paint(QPainter* painter, const QStyleOptionViewItem& option,
                   const QModelIndex& index) const override;
        bool editorEvent(QEvent* event, QAbstractItemModel* model,
                         const QStyleOptionViewItem& option,
                         const QModelIndex& index) override;

        // ── 状态查询 ──
        bool isChecked(int row) const;
        QList<int> checkedRows() const;

        // ── 状态管理 ──
        void clearAll();
        void setRowChecked(int row, bool checked);  ///< 编程式设置勾选（触发动画）

        // ── 回调 ──
        void setCheckChangeCallback(const CheckBoxChangeCallback& cb);

    private:
        void startAnimation(int row, bool bChecked);
        qreal progress(int row) const;
        void cleanupAnimation(int row);

        QAbstractItemView*              m_pView;
        QHash<int, QVariantAnimation*>  m_anims;
        QHash<int, qreal>               m_progress;
        QSet<int>                       m_checkedRows;
        CheckBoxChangeCallback          m_callback;
    };
}

#endif // __TKB_LIBRARY_BASETABLE_DELEGATE_CCHECKBOXDELEGATE_H__
