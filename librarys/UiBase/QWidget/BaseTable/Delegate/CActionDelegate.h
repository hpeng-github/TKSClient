#pragma once

#include <QtWidgets/qstyleditemdelegate.h>
#include <QIcon>
#include <functional>
#include <vector>
#include <QColor>

namespace tkb
{
    /**
     * 通用操作按钮 delegate — 在单元格内绘制多个图标按钮
     * 无真实 QPushButton 子控件, 直接 painter 绘制, 透明背景
     * 支持 hover 高亮 + 点击回调
     */
    class DLL_TRANS_BASETABLE CActionDelegate : public QStyledItemDelegate
    {
    public:
        using IconFunc  = std::function<QIcon(int row)>;
        using ClickFunc = std::function<void(int row)>;

        explicit CActionDelegate(QObject* parent = nullptr);
        ~CActionDelegate() override;

        /// 注册一个按钮: iconFunc 返回该行的图标, clickFunc 为点击回调
        void addButton(IconFunc iconFunc, ClickFunc clickFunc);

        void paint(QPainter* painter, const QStyleOptionViewItem& option,
                   const QModelIndex& index) const override;
        bool editorEvent(QEvent* event, QAbstractItemModel* model,
                         const QStyleOptionViewItem& option,
                         const QModelIndex& index) override;

        QSize sizeHint(const QStyleOptionViewItem& option,
                       const QModelIndex& index) const override;

    private:
        struct SButton
        {
            IconFunc   iconFunc;
            ClickFunc  clickFunc;
        };
        std::vector<SButton> m_buttons;

        int  m_iconSize;
        int  m_spacing;
        int  m_btnHitSize;     // 点击命中区域大小

        /// 计算各按钮的 x 坐标 (居中排列)
        std::vector<int> calcButtonX(const QRect& cellRect) const;
        /// 检测鼠标在哪个按钮上, 返回按钮索引 (-1 = 无)
        int  hitTest(const QPoint& pos, const QRect& cellRect) const;
    };
}
