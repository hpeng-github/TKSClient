/****************************************************************************
 *  @brief  ：筛选标签栏 — 支持单选标签 + 下拉多选两种按钮类型
 *  @author  hxp
 *  @date   : 2026-11-12
 *  @notices：
 *     - 1.0：composite widget，封装 QPushButton/QToolButton/QMenu 布局
 *           通用组件，可用于行情/交易/策略等任何面板的筛选标签栏
 *     - 2.0：分层 ID 体系 (6位 MMXXPP), Tab 的 ID 编码层级 (100100/200101),
 *           setLayerVisible 按前缀匹配整层显隐
 ****************************************************************************/

#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CFILTERTABBAR_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CFILTERTABBAR_H__

#include <utils_ui/commonDef.h>
#include <QWidget/BaseWidget/CWidget.h>

class QToolButton;

namespace tkb
{
    TK_CLS_PTR_DECL(CFilterTabBarPrivate);

    /**
     * 筛选标签栏
     *
     * 按钮类型：
     *   - Tab:       QPushButton checkable + autoExclusive（单选切换）
     *   - Dropdown:  QToolButton + QMenu（多选，弹出菜单勾选）
     *   - SingleDropdown: QToolButton + QMenu（单选, 向上弹出, 底部栏场景）
     *
     * 分层 ID 体系 (6位: MMXXPP):
     *   前两位 MM = 菜单类型: 10=股票, 20=期货
     *   中两位 XX = 市场:    00=全部, 01=中金所, 02=上期所, 03=大商所, ...
     *   后两位 PP = 品种:    00=全部, 01+=具体品种
     *   示例:
     *     100100 = 沪A (股票, 市场01, 品种00)
     *     200000 = 期货-全部 (品种行"全部"按钮)
     *     200100 = 中金所 (期货, 市场01, 品种00=市场标签)
     *     200101 = IF   (期货, 市场01中金所, 品种01)
     *     200201 = CU   (期货, 市场02上期所, 品种01)
     *   setLayerVisible(nLayerID) 按前缀匹配整层显隐:
     *     setLayerVisible(100000, false) → 隐藏所有 10xxxx
     *     setLayerVisible(200000, true)  → 显示所有 20xxxx
     *     setLayerVisible(200100, true)  → 只显示 2001xx (中金所品种)
     *   市场层操作不隐藏市场标签本身 (200100 等始终可见)。
     *   Dropdown/Separator 无 ID, 通过 nLayerID 参数归入某层。
     *   用 selectTab(r_int32) 设置默认选中的单选标签。
     */
    class DLL_TRANS_CUSTOMWIDGET CFilterTabBar : public CWidget
    {
        TK_CLS_IMPL_DECL(CFilterTabBarPrivate, CWidget);

    public:
        explicit CFilterTabBar(QWidget* parent = nullptr);
        virtual ~CFilterTabBar();

        /** 添加单选标签按钮（与其他单选标签互斥）
         *  @param nID  按钮 ID, 同时编码层级 (如 100001=股票, 210001=中金所品种)
         *  @param bCompact  紧凑模式 (小字体/矮高度, 用于品种行)
         *  @param iconPath  图标 SVG 路径 (可选)
         */
        void addTab(r_int32 nID, const QString& label, bool bCompact = false,
                    const QString& iconPath = QString());

        /** 在最右侧添加单选标签按钮（stretch 之后，用于"自选股"等独立入口） */
        void addTabRight(r_int32 nID, const QString& label,
                         const QString& iconPath = QString());

        /** 选中第 nIndex 个单选标签（0-based） */
        void selectTab(r_int32 nIndex);

        /** 按 ID 查找单选标签索引, 未找到返回 -1 */
        r_int32 findTabIndex(r_int32 nTabID) const;

        /** 设置指定 ID 的单选标签可见性 */
        void setTabVisible(r_int32 nID, bool bVisible);

        /** 批量更新模式: 在 begin/end 之间, setLayerVisible/setTabVisible
         *  跳过 updateScrollLayout, endBatchUpdate 时只重算一次. 支持嵌套 (深度计数). */
        void beginBatchUpdate();
        void endBatchUpdate();

        /** 添加下拉多选标签按钮（弹出菜单，可勾选多项） */
        QToolButton* addDropdown(const QString& label, const QStringList& items,
                                 const QList<bool>& checked = {},
                                 r_int32 nLayerID = 0,
                                 const QString& iconPath = QString());

        /** 添加单选下拉标签按钮（QToolButton, 向上弹出, 底部栏场景）
         *  视觉风格同 addDropdown, 但菜单项单选（选一项自动取消其他）, 按钮文字更新为选中项
         *  弹出方向向上, 按钮箭头为向上 ^
         *  @param label  初始按钮文字（如"市场"）
         *  @param items  选项列表
         *  @param nDefaultIndex  默认选中项索引
         *  @param nLayerID  分层 ID (0=不归层, >0 可通过 setLayerVisible 整层显隐)
         *  @param iconPath  图标路径（可选）
         *  @return QToolButton 指针, 用 menu()->triggered 连接回调
         */
        QToolButton* addSingleDropdown(const QString& label, const QStringList& items,
                                       r_int32 nDefaultIndex = 0, r_int32 nLayerID = 0,
                                       const QString& iconPath = QString());

        /** 添加竖直分隔线 */
        void addSeparator(r_int32 nLayerID = 0);

        /** 清空所有控件 (保留 stretch), 用于重建内容 */
        void clear();

        /** 开始新的一行 (后续 add* 调用的控件放在新行, 适用于双排布局) */
        void newRow();

        /** 切换后续 add* 调用的目标行 (支持懒创建标签追加到已存在的行, 如第一行品种标签) */
        void setCurrentRow(r_int32 nRow);

        /** 设置某行的可见性 (整行 show/hide, QVBoxLayout 自动重算) */
        void setRowVisible(r_int32 nRow, bool bVisible);

        /** 启用某行的滚动箭头 (品种行标签过多时左右箭头滚动, 每个标签完整显示) */
        void setScrollableRow(r_int32 nRow);

        /** 按分层 ID 显隐整层控件
         *  Tab 按钮通过 ID 前缀匹配 (如 200000 匹配所有 2xxxxx)
         *  Dropdown/Separator 通过注册的 nLayerID 匹配
         */
        void setLayerVisible(r_int32 nLayerID, bool bVisible);

        /** 获取下拉标签中已勾选的项列表 */
        QStringList checkedItems(QToolButton* btn) const;

    protected:
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam,
                                 QString qsParam, void* pParam) override;

        virtual void resizeEvent(QResizeEvent* e) override;

    private:
        void updateScrollLayout();
        void scrollTabs(r_int32 nDir);
    };
} // namespace tkb
#endif // __TKB_LIBRARY_CUSTOMWIDGET_CFILTERTABBAR_H__
