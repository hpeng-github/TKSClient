#include "CFilterTabBar.h"
#include <QWidget/BaseWidget/CPushButton.h>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QMenu>
#include <QtWidgets/QFrame>
#include <QtWidgets/QHBoxLayout>
#include <QtCore/QMap>
#include <QtWidgets/QButtonGroup>
#include <QtGui/QAction>
#include <QtGui/QIcon>
#include <QtGui/QMouseEvent>
#include <QtCore/QSize>
#include <QtSvg/QSvgRenderer>
#include <QtGui/QPainter>
#include <QtGui/QPixmap>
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

    // 渲染 SVG 为指定颜色的 QPixmap
    static QPixmap renderSvgIcon(const QString& svgPath, const QColor& color, r_int32 size)
    {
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
        QList<CWidget*>     rowWidgets;
        QList<CPushButton*>  singleTabBtns;

        // 非 Tab 控件 (Dropdown/Separator) 的分层注册
        QMap<r_int32, QList<QWidget*> > layerWidgets;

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

        impl->currentBtnGroup = new QButtonGroup(this);
        impl->currentBtnGroup->setExclusive(true);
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
        impl->currentRow->insertWidget(impl->currentRow->count() - 1, pBtn);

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
                impl->singleTabBtns[i]->setVisible(bVisible);
                break;
            }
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

        impl->currentRow->insertWidget(impl->currentRow->count() - 1, pBtn);

        impl->addLayerWidget(nLayerID, pBtn);
        return pBtn;
    }

    void CFilterTabBar::addSeparator(r_int32 nLayerID /*= 0*/)
    {
        QFrame* pSep = new QFrame(this);
        pSep->setFrameShape(QFrame::VLine);
        pSep->setFixedHeight(16);
        pSep->setObjectName("filter_tab_sep");
        impl->currentRow->insertWidget(impl->currentRow->count() - 1, pSep);

        impl->addLayerWidget(nLayerID, pSep);
    }

    void CFilterTabBar::clear()
    {
        // 删除所有行布局及其控件, 重新创建第一行
        while (impl->mainLayout->count() > 0)
        {
            QLayoutItem* pItem = impl->mainLayout->takeAt(0);
            if (pItem->layout())
            {
                QLayout* pRow = pItem->layout();
                while (pRow->count() > 0)
                {
                    QLayoutItem* pChild = pRow->takeAt(0);
                    if (pChild->widget()) delete pChild->widget();
                    delete pChild;
                }
                delete pRow;
            }
            delete pItem;
        }
        impl->singleTabBtns.clear();
        impl->layerWidgets.clear();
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
            "  image: url(:/btn_quote/image/svg/button/Quote/tk_img_arrow_up.svg);"
            "  width: 10px;"
            "  height: 6px;"
            "}"
        );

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

        impl->currentRow->insertWidget(impl->currentRow->count() - 1, pBtn);

        impl->addLayerWidget(nLayerID, pBtn);
        return pBtn;
    }

    void CFilterTabBar::setRowVisible(r_int32 nRow, bool bVisible)
    {
        if (nRow >= 0 && nRow < impl->rowWidgets.size())
            impl->rowWidgets[nRow]->setVisible(bVisible);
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
            impl->singleTabBtns[i]->setVisible(bVisible);
        }

        // 非 Tab 控件 (Dropdown/Separator): 按注册的 layerID 匹配
        QMap<r_int32, QList<QWidget*> >::iterator it = impl->layerWidgets.find(nLayerID);
        if (it != impl->layerWidgets.end())
        {
            for (QWidget* pW : it.value())
                pW->setVisible(bVisible);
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
