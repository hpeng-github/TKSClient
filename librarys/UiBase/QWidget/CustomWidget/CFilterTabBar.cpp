#include "CFilterTabBar.h"
#include <QWidget/BaseWidget/CPushButton.h>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QMenu>
#include <QtWidgets/QFrame>
#include <QtWidgets/QHBoxLayout>
#include <QtCore/QMap>
#include <QtCore/QHash>
#include <QtWidgets/QButtonGroup>
#include <QtGui/QAction>
#include <QtGui/QIcon>
#include <QtGui/QMouseEvent>
#include <QtGui/QResizeEvent>
#include <QtCore/QSize>
#include <QtSvg/QSvgRenderer>
#include <QtGui/QPainter>
#include <QtGui/QPixmap>
#include <QtAwesome/QtAwesome.h>
#include <UiResource/CQtAwesomeHelper.h>
#include <UiResource/CThemeManager.h>

namespace tkb
{
    // 现代化弹出菜单样式 — 暗色背景、圆角、hover 高亮
    static const char* modernMenuQss()
    {
        return
            "QMenu {"
            "  background-color: #121829;"
            "  border: 1px solid #2D3A50;"
            "  border-radius: 6px;"
            "  padding: 6px;"
            "}"
            "QMenu::item {"
            "  padding: 8px 32px 8px 28px;"
            "  border-radius: 4px;"
            "  color: #C9D0D6;"
            "  min-width: 60px;"
            "}"
            "QMenu::item:selected {"
            "  background-color: #1E2D45;"
            "  color: #FFFFFF;"
            "}"
            "QMenu::item:checked {"
            "  color: #409EFF;"
            "  font-weight: 600;"
            "}"
            "QMenu::separator {"
            "  height: 1px;"
            "  background: #2D3A50;"
            "  margin: 4px 10px;"
            "}";
    }

    // SVG 图标缓存: key = svgPath + color hex + size
    static QHash<QString, QPixmap>& svgIconCache()
    {
        static QHash<QString, QPixmap> s_cache;
        return s_cache;
    }

    // 渲染 SVG 为指定颜色的 QPixmap (带缓存)
    static QPixmap renderSvgIcon(const QString& svgPath, const QColor& color, r_int32 size)
    {
        QString key = svgPath + QStringLiteral("|%1|%2x%3").arg(color.name()).arg(size).arg(size);
        QHash<QString, QPixmap>& cache = svgIconCache();
        QHash<QString, QPixmap>::iterator it = cache.find(key);
        if (it != cache.end())
            return it.value();

        QSvgRenderer renderer(svgPath);
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
        renderer.render(&painter);
        painter.end();

        // 用 SourceIn 着色：保留 alpha，替换颜色
        QPainter p2(&pixmap);
        p2.setCompositionMode(QPainter::CompositionMode_SourceIn);
        p2.fillRect(pixmap.rect(), color);

        cache.insert(key, pixmap);
        return pixmap;
    }

    // 构建 3 态 QIcon（normal / hover / checked）
    static QIcon buildTriStateIcon(const QString& svgPath)
    {
        const r_int32 iconSize = 14;
        QIcon icon;
        icon.addPixmap(renderSvgIcon(svgPath, TK_CLR(CLR_TXT_QuoteNormal), iconSize), QIcon::Normal,  QIcon::Off);
        icon.addPixmap(renderSvgIcon(svgPath, TK_CLR(CLR_TXT_Normal),      iconSize), QIcon::Active,  QIcon::Off);
        icon.addPixmap(renderSvgIcon(svgPath, TK_CLR(CLR_Nav_Indicator),   iconSize), QIcon::Normal,  QIcon::On);
        return icon;
    }

    // QMenu 子类：点击 checkable action 时不关闭菜单
    class KeepOpenMenu : public QMenu
    {
    public:
        explicit KeepOpenMenu(QWidget* parent = nullptr) : QMenu(parent) {}
    protected:
        void mouseReleaseEvent(QMouseEvent* e) override
        {
            QAction* act = actionAt(e->pos());
            if (act && act->isCheckable()) {
                act->toggle();
                return;
            }
            QMenu::mouseReleaseEvent(e);
        }
    };

    class CFilterTabBarPrivate
    {
    public:
        CFilterTabBarPrivate(CFilterTabBar* _this)
            : impl(_this)
            , mainLayout(nullptr)
            , currentRowWidget(nullptr)
            , currentRow(nullptr)
            , currentBtnGroup(nullptr)
        {}

        CFilterTabBar*      impl;
        QVBoxLayout*        mainLayout;
        CWidget*            currentRowWidget;
        QHBoxLayout*        currentRow;
        QButtonGroup*       currentBtnGroup;
        r_int32             currentRowIndex = 0;
        QList<CWidget*>     rowWidgets;
        QList<QButtonGroup*> rowBtnGroups;
        QList<CPushButton*>  singleTabBtns;
        QList<r_int32>       singleTabRows;   // 与 singleTabBtns 平行: 每个 tab 所属行索引

        // 非 Tab 控件 (Dropdown/Separator) 的分层注册
        QMap<r_int32, QList<QWidget*> > layerWidgets;

        // 滚动行支持
        r_int32            scrollRow = -1;       // 启用滚动的行索引 (-1=未启用)
        r_int32            scrollOffset = 0;     // 当前滚动位置 (首个可见标签索引)
        QToolButton*       btnScrollLeft = nullptr;
        QToolButton*       btnScrollRight = nullptr;

        // 批量更新: 延迟 updateScrollLayout 到 endBatchUpdate
        r_int32            m_nBatchDepth = 0;
        bool               m_bLayoutDirty = false;

        // Tab 宽度缓存 (button ID → 自然宽度, 首次计算后缓存)
        QHash<r_int32, int> m_cachedTabWidths;

        /// 获取按钮自然宽度 (带缓存)
        int cachedTabWidth(CPushButton* btn)
        {
            int w = m_cachedTabWidths.value(btn->id(), -1);
            if (w < 0) { w = btn->sizeHint().width(); m_cachedTabWidths[btn->id()] = w; }
            return w;
        }

        void addLayerWidget(r_int32 nLayerID, QWidget* pW)
        {
            if (nLayerID > 0)
                layerWidgets[nLayerID].append(pW);
        }
    };

    /************************************************************************/
    /* class CFilterTabBar                                                 */
    /************************************************************************/
    CFilterTabBar::CFilterTabBar(QWidget* parent /*= nullptr*/)
        : CWidget("filter_tab_bar", parent)
    {
        impl = boost::make_shared<CFilterTabBarPrivate>(this);

        impl->mainLayout = new QVBoxLayout(this);
        impl->mainLayout->setContentsMargins(10, 0, 2, 0);
        impl->mainLayout->setSpacing(0);
        newRow();
    }

    CFilterTabBar::~CFilterTabBar()
    {
    }

    void CFilterTabBar::newRow()
    {
        // 用 CWidget 而非 QWidget, 透明背景继承父窗口
        impl->currentRowWidget = new CWidget("filter_tab_row", this);
        impl->currentRowWidget->setBackgroundColor(CLR_NONE);
        impl->currentRow = new QHBoxLayout(impl->currentRowWidget);
        impl->currentRow->setContentsMargins(0, 0, 0, 0);
        impl->currentRow->setSpacing(6);
        impl->currentRow->addStretch();
        impl->mainLayout->addWidget(impl->currentRowWidget);
        impl->rowWidgets.append(impl->currentRowWidget);
        impl->currentRowIndex = impl->rowWidgets.size() - 1;

        impl->currentBtnGroup = new QButtonGroup(this);
        impl->currentBtnGroup->setExclusive(true);
        impl->rowBtnGroups.append(impl->currentBtnGroup);
    }

    void CFilterTabBar::setCurrentRow(r_int32 nRow)
    {
        if (nRow < 0 || nRow >= impl->rowWidgets.size())
            return;

        impl->currentRowWidget = impl->rowWidgets[nRow];
        impl->currentRow = static_cast<QHBoxLayout*>(impl->currentRowWidget->layout());
        impl->currentBtnGroup = impl->rowBtnGroups.value(nRow, nullptr);
        impl->currentRowIndex = nRow;
    }

    // 插入到该行 stretch 之前 (stretch 之后可能还有右滚动箭头, 不能直接 count()-1)
    static r_int32 insertIndexBeforeStretch(QHBoxLayout* pRow)
    {
        for (r_int32 i = 0; i < pRow->count(); ++i)
        {
            QLayoutItem* pItem = pRow->itemAt(i);
            if (pItem && pItem->spacerItem())
                return i;
        }
        return pRow->count();
    }

    void CFilterTabBar::addTab(r_int32 nID, const QString& label, bool bCompact,
                                const QString& iconPath)
    {
        CPushButton* pBtn = new CPushButton(nID, this);
        pBtn->setText(label);
        pBtn->setObjectName("filter_tab_btn");
        pBtn->setCheckable(true);
        pBtn->setFixedHeight(bCompact ? 26 : 28);
        if (bCompact)
            pBtn->setStyleSheet("font-size:12px;padding:2px 10px;");
        pBtn->setCursor(Qt::PointingHandCursor);
        impl->singleTabBtns.append(pBtn);
        impl->singleTabRows.append(impl->currentRowIndex);
        if (!iconPath.isEmpty())
        {
            pBtn->setIcon(buildTriStateIcon(iconPath));
            pBtn->setIconSize(QSize(14, 14));
        }
        QObject::connect(pBtn, &QAbstractButton::clicked, this, [this]() {
            QList<QToolButton*> dropdowns = findChildren<QToolButton*>();
            for (QToolButton* b : dropdowns) {
                b->setChecked(false);
            }
        });
        impl->currentRow->insertWidget(insertIndexBeforeStretch(impl->currentRow), pBtn);

        // 加入当前行的按钮组 (行间互斥独立)
        if (impl->currentBtnGroup)
            impl->currentBtnGroup->addButton(pBtn);
    }

    void CFilterTabBar::selectTab(r_int32 nIndex)
    {
        if (nIndex >= 0 && nIndex < impl->singleTabBtns.size())
            impl->singleTabBtns[nIndex]->setChecked(true);
    }

    r_int32 CFilterTabBar::findTabIndex(r_int32 nTabID) const
    {
        for (r_int32 i = 0; i < impl->singleTabBtns.size(); ++i)
            if (impl->singleTabBtns[i]->id() == nTabID)
                return i;
        return -1;
    }

    void CFilterTabBar::setTabVisible(r_int32 nID, bool bVisible)
    {
        for (r_int32 i = 0; i < impl->singleTabBtns.size(); ++i)
        {
            if (impl->singleTabBtns[i]->id() == nID)
            {
                impl->singleTabBtns[i]->setProperty("layerHidden", !bVisible);
                impl->singleTabBtns[i]->setVisible(bVisible);
                break;
            }
        }
        if (impl->scrollRow >= 0)
        {
            if (impl->m_nBatchDepth > 0)
                impl->m_bLayoutDirty = true;
            else
                updateScrollLayout();
        }
    }

    void CFilterTabBar::beginBatchUpdate()
    {
        impl->m_nBatchDepth++;
    }

    void CFilterTabBar::endBatchUpdate()
    {
        if (impl->m_nBatchDepth > 0)
            impl->m_nBatchDepth--;
        if (impl->m_nBatchDepth == 0 && impl->m_bLayoutDirty)
        {
            impl->m_bLayoutDirty = false;
            updateScrollLayout();
        }
    }

    void CFilterTabBar::addTabRight(r_int32 nID, const QString& label,
                                     const QString& iconPath /*= QString()*/)
    {
        CPushButton* pBtn = new CPushButton(nID, this);
        pBtn->setText(label);
        pBtn->setObjectName("filter_tab_btn");
        pBtn->setCheckable(true);
        pBtn->setFixedHeight(28);
        pBtn->setCursor(Qt::PointingHandCursor);
        impl->singleTabBtns.append(pBtn);
        impl->singleTabRows.append(impl->currentRowIndex);
        if (!iconPath.isEmpty())
        {
            pBtn->setIcon(buildTriStateIcon(iconPath));
            pBtn->setIconSize(QSize(14, 14));
        }
        QObject::connect(pBtn, &QAbstractButton::clicked, this, [this]() {
            QList<QToolButton*> dropdowns = findChildren<QToolButton*>();
            for (QToolButton* b : dropdowns) {
                b->setChecked(false);
            }
        });
        impl->currentRow->addWidget(pBtn);

        if (impl->currentBtnGroup)
            impl->currentBtnGroup->addButton(pBtn);
    }

    QToolButton* CFilterTabBar::addDropdown(const QString& label, const QStringList& items,
                                                  const QList<bool>& checked /*= {}*/,
                                                  r_int32 nLayerID /*= 0*/,
                                                  const QString& iconPath /*= QString()*/)
    {
        QToolButton* pBtn = new QToolButton(this);
        pBtn->setText(label);
        pBtn->setToolButtonStyle(Qt::ToolButtonTextOnly);
        pBtn->setPopupMode(QToolButton::MenuButtonPopup);
        pBtn->setObjectName("filter_tab_dropdown");
        pBtn->setFixedHeight(28);
        pBtn->setCursor(Qt::PointingHandCursor);
        pBtn->setCheckable(true);
        if (impl->currentBtnGroup)
            impl->currentBtnGroup->addButton(pBtn);
        if (!iconPath.isEmpty())
        {
            pBtn->setIcon(buildTriStateIcon(iconPath));
            pBtn->setIconSize(QSize(14, 14));
            pBtn->setToolButtonStyle(Qt::ToolButtonStyle::ToolButtonTextBesideIcon);
        }

        KeepOpenMenu* pMenu = new KeepOpenMenu(pBtn);
        pMenu->setObjectName("filter_tab_menu");
        pMenu->setStyleSheet(modernMenuQss());
        pMenu->setContentsMargins(0, 0, 0, 0);
        for (r_int32 i = 0; i < items.size(); ++i)
        {
            QAction* pAct = pMenu->addAction(items[i]);
            pAct->setCheckable(true);
            if (i < checked.size() && checked[i])
            {
                pAct->setChecked(true);
            }
        }
        pBtn->setMenu(pMenu);

        // 点击文字区域：切换选中状态，并取消其他按钮选中
        QObject::connect(pBtn, &QToolButton::clicked, this, [this, pBtn]() {
            if (pBtn->isChecked()) {
                QList<QAbstractButton*> allBtns = findChildren<QAbstractButton*>();
                for (QAbstractButton* b : allBtns) {
                    if (b != pBtn) b->setChecked(false);
                }
            }
        });

        // 菜单关闭时：有勾选项则保持选中，否则取消
        QObject::connect(pMenu, &QMenu::aboutToHide, pBtn, [pBtn, pMenu]() {
            bool hasChecked = false;
            const QList<QAction*>& acts = pMenu->actions();
            for (QAction* a : acts) {
                if (a->isChecked()) { hasChecked = true; break; }
            }
            if (hasChecked) {
                QList<QAbstractButton*> allBtns = pBtn->parentWidget()->findChildren<QAbstractButton*>();
                for (QAbstractButton* b : allBtns) {
                    if (b != pBtn) b->setChecked(false);
                }
                pBtn->setChecked(true);
            }
        });

        impl->currentRow->insertWidget(insertIndexBeforeStretch(impl->currentRow), pBtn);

        impl->addLayerWidget(nLayerID, pBtn);
        return pBtn;
    }

    void CFilterTabBar::addSeparator(r_int32 nLayerID /*= 0*/)
    {
        QFrame* pSep = new QFrame(this);
        pSep->setFrameShape(QFrame::VLine);
        pSep->setFixedHeight(16);
        pSep->setObjectName("filter_tab_sep");
        impl->currentRow->insertWidget(insertIndexBeforeStretch(impl->currentRow), pSep);

        impl->addLayerWidget(nLayerID, pSep);
    }

    void CFilterTabBar::clear()
    {
        // 删除所有行及其控件, 重新创建第一行
        while (impl->mainLayout->count() > 0)
        {
            QLayoutItem* pItem = impl->mainLayout->takeAt(0);
            // 行通过 addWidget 添加, takeAt 返回的是 widget item, 需显式删除行控件 (含其布局)
            if (pItem->widget())
                delete pItem->widget();
            delete pItem;
        }
        impl->singleTabBtns.clear();
        impl->singleTabRows.clear();
        impl->layerWidgets.clear();
        impl->m_cachedTabWidths.clear();
        impl->rowWidgets.clear();
        impl->rowBtnGroups.clear();
        impl->currentRowIndex = 0;

        // 重置滚动状态 (箭头按钮随行控件已删除)
        impl->scrollRow = -1;
        impl->scrollOffset = 0;
        impl->btnScrollLeft = nullptr;
        impl->btnScrollRight = nullptr;

        newRow();
    }

    // QMenu 子类 — showEvent 中将自己移到父控件上方 (向上弹出)
    class UpwardMenu : public QMenu
    {
    public:
        explicit UpwardMenu(QWidget* parent = nullptr) : QMenu(parent) {}
    protected:
        void showEvent(QShowEvent* e) override
        {
            QMenu::showEvent(e);
            QWidget* pParent = parentWidget();
            if (pParent)
            {
                QPoint pt = pParent->mapToGlobal(QPoint(0, 0));
                move(pt.x(), pt.y() - height());
            }
        }
    };

    QToolButton* CFilterTabBar::addSingleDropdown(const QString& label, const QStringList& items,
                                                      r_int32 nDefaultIndex, r_int32 nLayerID,
                                                      const QString& iconPath)
    {
        QToolButton* pBtn = new QToolButton(this);
        pBtn->setText(label);
        pBtn->setToolButtonStyle(Qt::ToolButtonTextOnly);
        pBtn->setPopupMode(QToolButton::MenuButtonPopup);
        pBtn->setObjectName("filter_tab_market");
        pBtn->setFixedHeight(28);
        pBtn->setMinimumWidth(140);
        pBtn->setCursor(Qt::PointingHandCursor);
        if (!iconPath.isEmpty())
        {
            pBtn->setIcon(buildTriStateIcon(iconPath));
            pBtn->setIconSize(QSize(14, 14));
            pBtn->setToolButtonStyle(Qt::ToolButtonStyle::ToolButtonTextBesideIcon);
        }

        // 卡片样式 + 向上箭头 ^ (QSS 控制 menu-arrow image)
        pBtn->setStyleSheet(
            "QToolButton {"
            "  background-color: #121829;"
            "  border: 1px solid #2D3A50;"
            "  border-radius: 4px;"
            "  padding: 0 8px;"
            "  margin: 0 4px;"
            "  color: #C9D0D6;"
            "  font-weight: 500;"
            "}"
            "QToolButton:hover {"
            "  border-color: #409EFF;"
            "}"
            "QToolButton:pressed {"
            "  background-color: #1A2333;"
            "}"
            "QToolButton::menu-button {"
            "  border: none;"
            "  border-left: 1px solid #2D3A50;"
            "  background: transparent;"
            "  width: 18px;"
            "}"
            "QToolButton::menu-arrow {"
            "  image: url(:/btn_quote/image/svg/Quote/tk_img_arrow_up.svg);"
            "  width: 10px;"
            "  height: 6px;"
            "}"
        );

        // 整个按钮点击都弹出菜单 (不仅限于右侧箭头区)
        QObject::connect(pBtn, &QToolButton::clicked, pBtn, [pBtn]() {
            pBtn->showMenu();
        });

        // 菜单 — 向上弹出, 单选
        UpwardMenu* pMenu = new UpwardMenu(pBtn);
        pMenu->setObjectName("filter_tab_menu");
        pMenu->setStyleSheet(modernMenuQss());
        pMenu->setContentsMargins(0, 0, 0, 0);
        for (r_int32 i = 0; i < items.size(); ++i)
        {
            QAction* pAct = pMenu->addAction(items[i]);
            pAct->setCheckable(true);
            if (i == nDefaultIndex)
                pAct->setChecked(true);
        }
        pBtn->setMenu(pMenu);

        // 单选行为: 点击一项后取消其他, 更新按钮文字
        QObject::connect(pMenu, &QMenu::triggered, pBtn, [pBtn, pMenu](QAction* triggeredAct) {
            triggeredAct->setChecked(true);
            const QList<QAction*>& acts = pMenu->actions();
            for (QAction* a : acts)
            {
                if (a != triggeredAct) a->setChecked(false);
            }
            pBtn->setText(triggeredAct->text());
        });

        impl->currentRow->insertWidget(insertIndexBeforeStretch(impl->currentRow), pBtn);

        impl->addLayerWidget(nLayerID, pBtn);
        return pBtn;
    }

    void CFilterTabBar::setRowVisible(r_int32 nRow, bool bVisible)
    {
        if (nRow >= 0 && nRow < impl->rowWidgets.size())
            impl->rowWidgets[nRow]->setVisible(bVisible);
    }

    void CFilterTabBar::setScrollableRow(r_int32 nRow)
    {
        if (nRow < 0 || nRow >= impl->rowWidgets.size())
            return;

        impl->scrollRow = nRow;
        impl->scrollOffset = 0;

        // 创建左右滚动箭头
        if (!impl->btnScrollLeft)
        {
            // 暗色背景下高可见度滚动箭头
            const char* scrollBtnQss =
                "QToolButton {"
                "  background-color: rgba(255, 255, 255, 15);"
                "  border: 1px solid rgba(255, 255, 255, 30);"
                "  border-radius: 4px;"
                "  padding: 0px;"
                "}"
                "QToolButton:hover {"
                "  background-color: rgba(64, 158, 255, 60);"
                "  border: 1px solid rgba(64, 158, 255, 120);"
                "}"
                "QToolButton:pressed {"
                "  background-color: rgba(64, 158, 255, 100);"
                "}"
                "QToolButton:disabled {"
                "  background-color: transparent;"
                "  border: 1px solid rgba(255, 255, 255, 10);"
                "}";

            // QtAwesome <> 箭头图标 (angle_left / angle_right)
            tkb::CQtAwesomeHelper::instance()->init();
            QVariantMap iconOpts{
                {"color", QVariant::fromValue(QColor("#C9D0D6"))},
                {"color-active", QVariant::fromValue(QColor("#FFFFFF"))},
                {"color-disabled", QVariant::fromValue(QColor("#555555"))},
                {"size", 14}};

            impl->btnScrollLeft = new QToolButton(this);
            impl->btnScrollLeft->setObjectName("filter_tab_scroll_left");
            impl->btnScrollLeft->setFixedSize(24, 28);
            impl->btnScrollLeft->setCursor(Qt::PointingHandCursor);
            impl->btnScrollLeft->setAutoRaise(false);
            impl->btnScrollLeft->setStyleSheet(scrollBtnQss);
            impl->btnScrollLeft->setIcon(tkb::CQtAwesomeHelper::instance()->icon(
                fa::fa_solid, fa::fa_angle_left, iconOpts));
            impl->btnScrollLeft->setIconSize(QSize(14, 14));
            impl->btnScrollLeft->setVisible(false);

            impl->btnScrollRight = new QToolButton(this);
            impl->btnScrollRight->setObjectName("filter_tab_scroll_right");
            impl->btnScrollRight->setFixedSize(24, 28);
            impl->btnScrollRight->setCursor(Qt::PointingHandCursor);
            impl->btnScrollRight->setAutoRaise(false);
            impl->btnScrollRight->setStyleSheet(scrollBtnQss);
            impl->btnScrollRight->setIcon(tkb::CQtAwesomeHelper::instance()->icon(
                fa::fa_solid, fa::fa_angle_right, iconOpts));
            impl->btnScrollRight->setIconSize(QSize(14, 14));
            impl->btnScrollRight->setVisible(false);

            QObject::connect(impl->btnScrollLeft, &QToolButton::clicked, this, [this]() {
                scrollTabs(-1);
            });
            QObject::connect(impl->btnScrollRight, &QToolButton::clicked, this, [this]() {
                scrollTabs(1);
            });
        }

        // 将箭头插入行布局: 左箭头在最前(index 0), 右箭头在最末(stretch 之后)
        QHBoxLayout* rowLayout = qobject_cast<QHBoxLayout*>(impl->rowWidgets[nRow]->layout());
        if (rowLayout)
        {
            rowLayout->insertWidget(0, impl->btnScrollLeft);
            rowLayout->addWidget(impl->btnScrollRight);  // 追加到 stretch 之后, 固定最右
        }

        updateScrollLayout();
    }

    void CFilterTabBar::updateScrollLayout()
    {
        if (impl->scrollRow < 0 || !impl->btnScrollLeft || !impl->btnScrollRight)
            return;

        CWidget* rowWidget = impl->rowWidgets.value(impl->scrollRow, nullptr);
        if (!rowWidget || !rowWidget->isVisible())
            return;

        QHBoxLayout* rowLayout = qobject_cast<QHBoxLayout*>(rowWidget->layout());
        if (!rowLayout)
            return;

        const int arrowW = 24;
        const int spacing = rowLayout->spacing();

        int availWidth = width()
            - impl->mainLayout->contentsMargins().left()
            - impl->mainLayout->contentsMargins().right();
        if (availWidth <= 0)
            return;

        // 该行的 tab 索引 (按所属行过滤, 而非固定范围: 支持懒创建标签追加到同一行)
        QList<int> rowTabs;
        for (int i = 0; i < impl->singleTabBtns.size(); ++i)
            if (impl->singleTabRows.value(i, -1) == impl->scrollRow)
                rowTabs.append(i);
        if (rowTabs.isEmpty())
            return;

        // 计算所有 "layer-visible" 标签的总宽度, 并锁定每个标签的自然宽度
        int totalW = 0;
        int visibleCount = 0;
        for (int i : rowTabs)
        {
            CPushButton* btn = impl->singleTabBtns[i];
            if (btn->property("layerHidden").toBool())
                continue;
            int w = impl->cachedTabWidth(btn);
            btn->setMinimumWidth(w);  // 防止压缩
            totalW += w;
            ++visibleCount;
        }
        if (visibleCount > 1)
            totalW += spacing * (visibleCount - 1);

        if (visibleCount == 0)
        {
            impl->btnScrollLeft->setVisible(false);
            impl->btnScrollRight->setVisible(false);
            return;
        }

        // 不溢出: 显示全部 layer-visible 标签, 隐藏箭头
        if (totalW <= availWidth)
        {
            impl->btnScrollLeft->setVisible(false);
            impl->btnScrollRight->setVisible(false);
            for (int i : rowTabs)
            {
                CPushButton* btn = impl->singleTabBtns[i];
                if (btn->property("layerHidden").toBool())
                    btn->setVisible(false);
                else
                    btn->setVisible(true);
            }
            impl->scrollOffset = 0;
            return;
        }

        // 溢出: 显示箭头
        impl->btnScrollLeft->setVisible(true);
        impl->btnScrollRight->setVisible(true);

        int effectiveW = availWidth - arrowW * 2 - spacing * 2;
        if (effectiveW <= 0)
            effectiveW = availWidth - arrowW * 2;

        // 构建 layer-visible 标签的索引列表 (相对于 singleTabBtns)
        QList<int> visIdx;
        for (int i : rowTabs)
        {
            if (!impl->singleTabBtns[i]->property("layerHidden").toBool())
                visIdx.append(i);
        }
        const int visN = visIdx.size();
        if (visN == 0)
            return;

        // 限制 scrollOffset 到有效范围
        if (impl->scrollOffset < 0)
            impl->scrollOffset = 0;
        if (impl->scrollOffset >= visN)
            impl->scrollOffset = visN - 1;

        // 从 scrollOffset 开始, 累加宽度直到放不下
        int curX = 0;
        int lastVisible = impl->scrollOffset;  // 最后一个能完整显示的 visIdx 索引
        for (int vi = impl->scrollOffset; vi < visN; ++vi)
        {
            CPushButton* btn = impl->singleTabBtns[visIdx[vi]];
            int w = impl->cachedTabWidth(btn);
            if (curX > 0 && curX + w > effectiveW)
                break;  // 此标签放不下, 停止
            curX += w;
            if (vi > impl->scrollOffset)
                curX += spacing;
            lastVisible = vi;
        }

        // 设置可见性: scrollOffset..lastVisible 显示, 其余隐藏
        for (int vi = 0; vi < visN; ++vi)
        {
            CPushButton* btn = impl->singleTabBtns[visIdx[vi]];
            btn->setVisible(vi >= impl->scrollOffset && vi <= lastVisible);
        }

        // 启用/禁用箭头
        impl->btnScrollLeft->setEnabled(impl->scrollOffset > 0);
        impl->btnScrollRight->setEnabled(lastVisible < visN - 1);
    }

    void CFilterTabBar::scrollTabs(r_int32 nDir)
    {
        if (impl->scrollRow < 0)
            return;

        if (nDir < 0)
            impl->scrollOffset = qMax(0, impl->scrollOffset - 1);
        else
            impl->scrollOffset = impl->scrollOffset + 1;

        updateScrollLayout();
    }

    void CFilterTabBar::resizeEvent(QResizeEvent* e)
    {
        CWidget::resizeEvent(e);
        updateScrollLayout();
    }

    void CFilterTabBar::setLayerVisible(r_int32 nLayerID, bool bVisible)
    {
        // 6位ID: MMXXPP (菜单/市场/品种)
        //   100000 级别用 /10000, 200100 级别用 /100, 单个用 ==
        r_int32 divisor;
        if (nLayerID % 10000 == 0)      divisor = 10000;  // 分类层 (100000, 200000)
        else if (nLayerID % 100 == 0)   divisor = 100;    // 市场品种层 (200100, 200200)
        else                             divisor = 1;      // 单个 Tab

        r_int32 prefix = nLayerID / divisor;

        // Tab 按钮: 按 ID 前缀匹配
        for (r_int32 i = 0; i < impl->singleTabBtns.size(); ++i)
        {
            r_int32 btnID = impl->singleTabBtns[i]->id();
            if (btnID / divisor != prefix)
                continue;
            // 市场层操作跳过市场标签本身 (市场标签始终可见)
            if (divisor == 100 && btnID == nLayerID)
                continue;
            impl->singleTabBtns[i]->setProperty("layerHidden", !bVisible);
            impl->singleTabBtns[i]->setVisible(bVisible);
        }

        // 非 Tab 控件 (Dropdown/Separator): 按注册的 layerID 匹配
        QMap<r_int32, QList<QWidget*> >::iterator it = impl->layerWidgets.find(nLayerID);
        if (it != impl->layerWidgets.end())
        {
            for (QWidget* pW : it.value())
                pW->setVisible(bVisible);
        }

        // 滚动行受影响时重算布局
        if (impl->scrollRow >= 0)
        {
            if (impl->m_nBatchDepth > 0)
                impl->m_bLayoutDirty = true;
            else
                updateScrollLayout();
        }
    }

    QStringList CFilterTabBar::checkedItems(QToolButton* btn) const
    {
        QStringList result;
        if (!btn) return result;

        QMenu* pMenu = btn->menu();
        if (!pMenu) return result;

        const QList<QAction*>& actions = pMenu->actions();
        for (QAction* pAct : actions)
        {
            if (pAct->isChecked())
            {
                result << pAct->text();
            }
        }
        return result;
    }

    bool CFilterTabBar::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam,
                                      QString qsParam, void* pParam)
    {
        return CWidget::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }
}
