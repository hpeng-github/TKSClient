/**
 *  @file    CMainNavigationWidget.cpp
 *  @brief   主导航栏实现 - 深色科技风
 *  @author  hxp
 *  @since   2023-08-29
 *
 *  重构说明（2026-11-11）：
 *    - 导航顺序调整为：首页 → 行情 → 交易 → 策略 → 工具（首页作为仪表盘入口）
 *    - 所有颜色/尺寸/圆角改用 CThemeManager Design Token，不再写魔法数字
 *    - 按钮内联 setStyleSheet 已移除，统一由全局 QSS（tks__main_navigation.qss）接管
 *    - 选中态通过 QPushButton::setProperty("active", "true") 表达，QSS 属性选择器匹配
 *    - 选中项图标重新渲染为强调色（CLR_Nav_Indicator），取消项恢复常态色
 *    - 选中项左边缘绘制竖条指示器（paintEvent），Material/Fluent 导航栏风格
 *    - 折叠/展开加 QPropertyAnimation 平滑过渡（150ms）
 *    - 图标改用 SVG 资源 + QSvgRenderer 动态着色，替代 QtAwesome
 */

#include "CMainNavigationWidget.h"
#include <QSvgRenderer>
#include <QWidget/BaseWidget/CWidgetList.h>
#include <UiResource/CThemeManager.h>
#include <QVariantAnimation>
#include <functional>

using namespace tkb;

namespace tkc
{
    /************************************************************************/
    /* 导航菜单定义                                                         */
    /************************************************************************/
    struct MainMenuInfo
    {
        const r_int32   m_nID;
        const char* m_name;
        const char* m_iconPath;
    };

    /**
     * 导航顺序：首页 → 行情 → 交易 → 策略 → 工具（首页作为仪表盘入口）
     * 底部固定：个人中心、设置
     */
    static MainMenuInfo s_menuInfos[] = {
        {tkb::G_ID_HOME,      "首页", ":/btn_main_menu/image/svg/MainMenu/tk_img_mainmenu_home.svg"},
        {tkb::G_ID_QUOTE,     "行情", ":/btn_main_menu/image/svg/MainMenu/tk_img_mainmenu_quote.svg"},
        {tkb::G_ID_TRADE,     "交易", ":/btn_main_menu/image/svg/MainMenu/tk_img_mainmenu_trade.svg"},
        {tkb::G_ID_STATEGY,   "策略", ":/btn_main_menu/image/svg/MainMenu/tk_img_mainmenu_strategy.svg"},
        {tkb::G_ID_AI,        "AI",   ":/btn_main_menu/image/svg/MainMenu/tk_img_mainmenu_ai.svg"},
        {tkb::G_ID_TOOLS,     "工具", ":/btn_main_menu/image/svg/MainMenu/tk_img_mainmenu_tool.svg"},
    };

    /** 构建 SVG 导航按钮图标（动态着色：baseColor 常态，hoverColor 悬停态） */
    static QIcon buildSvgIcon(const QString& svgPath,
                              const QColor& baseColor, const QColor& hoverColor, r_int32 nSize)
    {
        QSvgRenderer renderer(svgPath);
        if (!renderer.isValid())
            return QIcon();

        // 渲染 SVG 到透明 pixmap
        QPixmap srcPixmap(nSize, nSize);
        srcPixmap.fill(Qt::transparent);
        QPainter srcPainter(&srcPixmap);
        srcPainter.setRenderHint(QPainter::Antialiasing);
        renderer.render(&srcPainter);
        srcPainter.end();

        // 着色函数：用 CompositionMode_SourceIn 将非透明像素替换为目标颜色
        std::function<QPixmap(const QColor&)> tintPixmap = [&srcPixmap, nSize](const QColor& color) -> QPixmap {
            QPixmap pixmap(nSize, nSize);
            pixmap.fill(Qt::transparent);
            QPainter painter(&pixmap);
            painter.drawPixmap(0, 0, srcPixmap);
            painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
            painter.fillRect(pixmap.rect(), color);
            painter.end();
            return pixmap;
        };

        QIcon icon;
        icon.addPixmap(tintPixmap(baseColor),  QIcon::Normal,   QIcon::Off);
        icon.addPixmap(tintPixmap(hoverColor), QIcon::Active,   QIcon::Off);
        icon.addPixmap(tintPixmap(hoverColor), QIcon::Selected, QIcon::Off);
        return icon;
    }

    /************************************************************************/
    /* class CMainNavigationWidgetPrivate                                   */
    /************************************************************************/
    class CMainNavigationWidgetPrivate
    {
    public:
        CMainNavigationWidgetPrivate(CMainNavigationWidget* _this)
            : impl(_this)
            , m_mode(CMainNavigationWidget::ID_MODE_FOLD)
            , m_pMainLayout(nullptr)
            , m_pButtonLayout(nullptr)
            , m_pBottomLayout(nullptr)
            , m_pFoldAnimation(nullptr)
            , m_nActiveMenuID(-1)
        {
        }

        CMainNavigationWidget*                              impl;
        CMainNavigationWidget::Mode                         m_mode;
        tkb::CWidgetList*                                   m_pMainLayout;
        tkb::CWidgetList*                                   m_pButtonLayout;
        tkb::CWidgetList*                                   m_pBottomLayout;
        QMap<r_int32, QPushButton*>                             m_buttonMap;
        QMap<r_int32, QString>                                  m_iconPathMap;
        QPushButton*                                        m_pProfileButton;
        QPushButton*                                        m_pSettingsButton;
        QAbstractAnimation*                                 m_pFoldAnimation;
        r_int32                                                 m_nActiveMenuID;
        r_int32                                                 m_nIconSize;
    };


    /************************************************************************/
    /* class CMainNavigationWidget                                          */
    /************************************************************************/
    CMainNavigationWidget::CMainNavigationWidget(QWidget* parent /*= nullptr*/)
        : Super("main_navigation_widget", parent)
    {
        impl = boost::make_shared<CMainNavigationWidgetPrivate>(this);
        createUi();
    }

    CMainNavigationWidget::~CMainNavigationWidget()
    {
    }

    void CMainNavigationWidget::setBadgeCount(r_int32 nMenuID, r_int32 count)
    {
        m_badgeMap[nMenuID] = count;
        if (impl->m_buttonMap.contains(nMenuID))
        {
            QPushButton* pBtn = impl->m_buttonMap[nMenuID];
            if (pBtn && count > 0)
            {
                pBtn->setToolTip(QString("%1 (%2)").arg(pBtn->toolTip()).arg(count));
            }
        }
    }

    r_int32 CMainNavigationWidget::badgeCount(r_int32 nMenuID) const
    {
        return m_badgeMap.value(nMenuID, 0);
    }

    /**
     * 设置当前激活的导航菜单项
     * - setProperty("active") 让 QSS 属性选择器匹配选中态背景
     * - 选中项图标重新渲染为强调色（CLR_Nav_Indicator），取消项恢复常态色
     */
    void CMainNavigationWidget::setActiveMenu(r_int32 nMenuID)
    {
        QColor normalColor = TK_CLR(CLR_TXT_Normal);
        QColor hoverColor  = TK_CLR(CLR_TXT_DetailsNormal);
        QColor activeColor = TK_CLR(CLR_Nav_Indicator);

        // 先取消上一个激活：恢复常态图标
        if (impl->m_nActiveMenuID != -1 && impl->m_buttonMap.contains(impl->m_nActiveMenuID))
        {
            QPushButton* pPrev = impl->m_buttonMap[impl->m_nActiveMenuID];
            pPrev->setProperty("active", QVariant(false));
            pPrev->style()->unpolish(pPrev);
            pPrev->style()->polish(pPrev);

            QString qsPrevIcon = impl->m_iconPathMap.value(impl->m_nActiveMenuID);
            if (!qsPrevIcon.isEmpty())
            {
                pPrev->setIcon(buildSvgIcon(qsPrevIcon, normalColor, hoverColor, impl->m_nIconSize));
            }
        }

        // 设置新激活：图标渲染为强调色
        impl->m_nActiveMenuID = nMenuID;
        if (impl->m_buttonMap.contains(nMenuID))
        {
            QPushButton* pCur = impl->m_buttonMap[nMenuID];
            pCur->setProperty("active", QVariant(true));
            pCur->style()->unpolish(pCur);
            pCur->style()->polish(pCur);

            QString qsCurIcon = impl->m_iconPathMap.value(nMenuID);
            if (!qsCurIcon.isEmpty())
            {
                // 选中项：常态和悬停都用强调色，避免 hover 时褪色
                pCur->setIcon(buildSvgIcon(qsCurIcon, activeColor, activeColor, impl->m_nIconSize));
            }
        }

        // 触发重绘以更新左侧指示条位置
        update();
    }

    void CMainNavigationWidget::paintEvent(QPaintEvent* e)
    {
        tkb::CWidget::paintEvent(e);

        QPainter painter(this);
        painter.save();
        painter.setRenderHints(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);

        // 导航栏背景
        painter.setBrush(TK_CLR(CLR_Nav_Base));
        painter.drawRect(rect());

        // 选中项左侧指示条（Material/Fluent 导航栏风格）
        if (impl->m_nActiveMenuID != -1 && impl->m_buttonMap.contains(impl->m_nActiveMenuID))
        {
            QPushButton* pActiveBtn = impl->m_buttonMap[impl->m_nActiveMenuID];
            if (pActiveBtn)
            {
                QRect btnRect = pActiveBtn->geometry();
                const r_int32 barH = 28;
                const r_int32 barW = 3;
                r_int32 barY = btnRect.center().y() - barH / 2;
                painter.setBrush(TK_CLR(CLR_Nav_Indicator));
                painter.drawRoundedRect(QRect(0, barY, barW, barH), 1.5, 1.5);
            }
        }

        // 右侧分割线
        painter.setPen(QPen(TK_CLR(CLR_Nav_Border), 1));
        painter.drawLine(width() - 1, 0, width() - 1, height());

        painter.restore();
    }

    void CMainNavigationWidget::createUi()
    {
        // TODO: navWidth/spacing/btnSize 后续补充到 CThemeDef::EThemeMetrics
        const r_int32 NAV_WIDTH_COLLAPSE = 64;
        const r_int32 NAV_WIDTH_EXPAND   = 220;
        const r_int32 NAV_BTN_SIZE       = 44;
        const r_int32 ICON_SIZE          = 22;
        const r_int32 SPACING_SM         = 8;
        const r_int32 SPACING_XS         = 4;

        QColor normalColor = TK_CLR(CLR_TXT_Normal);
        QColor hoverColor  = TK_CLR(CLR_TXT_DetailsNormal);
        impl->m_nIconSize  = ICON_SIZE;

        // SVG 图标路径
        const QString profilePath = ":/btn_main_menu/image/svg/MainMenu/tk_img_mainmenu_profile.svg";
        const QString settingsPath = ":/btn_main_menu/image/svg/MainMenu/tk_img_mainmenu_setting.svg";

        // 初始折叠态
        setFixedWidth(NAV_WIDTH_COLLAPSE);

        impl->m_pMainLayout = new tkb::CWidgetList(Qt::Vertical, this);
        impl->m_pMainLayout->setBackgroundColor(tkb::CLR_NONE);  // 透明，让导航栏 paintEvent 的 CLR_Nav_Base 透出
        impl->m_pMainLayout->setSpacing(SPACING_SM);
        impl->m_pMainLayout->setMargin(SPACING_SM, SPACING_SM, SPACING_SM, SPACING_SM);

        // 顶部：导航按钮组
        impl->m_pButtonLayout = new tkb::CWidgetList(Qt::Vertical, impl->m_pMainLayout);
        impl->m_pButtonLayout->setBackgroundColor(tkb::CLR_NONE);
        impl->m_pButtonLayout->setSpacing(SPACING_XS);
        impl->m_pButtonLayout->setMargin(0, 0, 0, 0);

        r_int32 nMenuCount = _countof(s_menuInfos);
        for (r_int32 nIndex = 0; nIndex < nMenuCount; ++nIndex)
        {
            MainMenuInfo& info = s_menuInfos[nIndex];

            QPushButton* pBtn = new QPushButton(impl->m_pButtonLayout);
            pBtn->setObjectName(QString("nav_btn_%1").arg(info.m_nID));
            pBtn->setFixedSize(NAV_BTN_SIZE, NAV_BTN_SIZE);
            pBtn->resize(NAV_BTN_SIZE, NAV_BTN_SIZE);
            pBtn->setToolTip(info.m_name);
            pBtn->setProperty("active", QVariant(false));

            pBtn->setIcon(buildSvgIcon(info.m_iconPath, normalColor, hoverColor, ICON_SIZE));
            pBtn->setIconSize(QSize(ICON_SIZE, ICON_SIZE));

            connect(pBtn, &QPushButton::clicked, this, [this, info]() {
                deliverEvent(tkb::EVT_NAVIGATION_BTN_CLICKED, info.m_nID, 0, "", this);
            });

            impl->m_buttonMap[info.m_nID] = pBtn;
            impl->m_iconPathMap[info.m_nID] = info.m_iconPath;
            impl->m_pButtonLayout->addFixedWidget(pBtn, tkb::WAC_MIDDLE);
        }

        impl->m_pMainLayout->addStretchWidget(impl->m_pButtonLayout, 1, tkb::WAC_FILL, false);

        impl->m_pMainLayout->addStretchSpace(1);

        // 底部：个人中心 + 设置
        impl->m_pBottomLayout = new tkb::CWidgetList(Qt::Vertical, impl->m_pMainLayout);
        impl->m_pBottomLayout->setBackgroundColor(tkb::CLR_NONE);
        impl->m_pBottomLayout->setSpacing(SPACING_XS);
        impl->m_pBottomLayout->setMargin(0, 0, 0, 0);

        // 顶部弹性空间，把按钮推到底部
        impl->m_pBottomLayout->addStretchSpace(1);

        impl->m_pProfileButton = new QPushButton(impl->m_pBottomLayout);
        impl->m_pProfileButton->setObjectName("nav_profile_btn");
        impl->m_pProfileButton->setFixedSize(NAV_BTN_SIZE, NAV_BTN_SIZE);
        impl->m_pProfileButton->resize(NAV_BTN_SIZE, NAV_BTN_SIZE);
        impl->m_pProfileButton->setToolTip("个人中心");
        impl->m_pProfileButton->setIcon(buildSvgIcon(profilePath, normalColor, hoverColor, ICON_SIZE));
        impl->m_pProfileButton->setIconSize(QSize(ICON_SIZE, ICON_SIZE));
        impl->m_pBottomLayout->addFixedWidget(impl->m_pProfileButton, tkb::WAC_MIDDLE);

        // 个人中心按钮：连接点击事件
        connect(impl->m_pProfileButton, &QPushButton::clicked, this, [this]() {
            deliverEvent(tkb::EVT_NAVIGATION_BTN_CLICKED, tkb::G_ID_PROFILE, 0, "", this);
        });
        impl->m_buttonMap[tkb::G_ID_PROFILE] = impl->m_pProfileButton;
        impl->m_iconPathMap[tkb::G_ID_PROFILE] = profilePath;

        impl->m_pSettingsButton = new QPushButton(impl->m_pBottomLayout);
        impl->m_pSettingsButton->setObjectName("nav_settings_btn");
        impl->m_pSettingsButton->setFixedSize(NAV_BTN_SIZE, NAV_BTN_SIZE);
        impl->m_pSettingsButton->resize(NAV_BTN_SIZE, NAV_BTN_SIZE);
        impl->m_pSettingsButton->setToolTip("设置");
        impl->m_pSettingsButton->setIcon(buildSvgIcon(settingsPath, normalColor, hoverColor, ICON_SIZE));
        impl->m_pSettingsButton->setIconSize(QSize(ICON_SIZE, ICON_SIZE));
        impl->m_pBottomLayout->addFixedWidget(impl->m_pSettingsButton, tkb::WAC_MIDDLE);

        // 设置按钮：注册到 buttonMap 并连接点击事件
        connect(impl->m_pSettingsButton, &QPushButton::clicked, this, [this]() {
            deliverEvent(tkb::EVT_NAVIGATION_BTN_CLICKED, tkb::G_ID_SETTING, 0, "", this);
        });
        impl->m_buttonMap[tkb::G_ID_SETTING] = impl->m_pSettingsButton;
        impl->m_iconPathMap[tkb::G_ID_SETTING] = settingsPath;

        impl->m_pMainLayout->addStretchWidget(impl->m_pBottomLayout, 1, tkb::WAC_FILL, false);

        setInnerStretchWidget(impl->m_pMainLayout);
    }

    /**
     * 切换折叠/展开状态（平滑动画）
     */
    void CMainNavigationWidget::toggleExpand()
    {
        const r_int32 NAV_WIDTH_COLLAPSE = 64;

        if (impl->m_pFoldAnimation)
        {
            impl->m_pFoldAnimation->stop();
            delete impl->m_pFoldAnimation;
        }

        bool bVisible = isVisible();
        r_int32 nStartWidth = bVisible ? width() : 0;
        r_int32 nTargetWidth = bVisible ? 0 : NAV_WIDTH_COLLAPSE;
        impl->m_mode = bVisible ? ID_MODE_FOLD : ID_MODE_UNFOLD;

        if (!bVisible)
        {
            show();
        }

        // 解除固定宽度约束
        setMinimumWidth(0);
        setMaximumWidth(QWIDGETSIZE_MAX);

        QVariantAnimation* pAnim = new QVariantAnimation();
        pAnim->setDuration(150);
        pAnim->setStartValue(nStartWidth);
        pAnim->setEndValue(nTargetWidth);
        pAnim->setEasingCurve(QEasingCurve::OutCubic);

        connect(pAnim, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
            r_int32 nWidth = value.toInt();
            setGeometry(0, y(), nWidth, height());
            tkb::CWidgetList* pParentList = dynamic_cast<tkb::CWidgetList*>(parentWidget());
            if (pParentList)
            {
                pParentList->updateWidgetLength(this);
            }
        });

        connect(pAnim, &QVariantAnimation::finished, this, [this, nTargetWidth, bVisible]() {
            impl->m_pFoldAnimation = nullptr;
            if (nTargetWidth > 0)
            {
                // 显示完成，锁定宽度
                setFixedWidth(nTargetWidth);
            }
            else
            {
                // 隐藏完成
                hide();
            }
            tkb::CWidgetList* pParentList = dynamic_cast<tkb::CWidgetList*>(parentWidget());
            if (pParentList)
            {
                pParentList->updateWidgetLength(this);
            }
        });

        impl->m_pFoldAnimation = pAnim;
        pAnim->start(QAbstractAnimation::DeleteWhenStopped);
    }

    r_int32 CMainNavigationWidget::navWidth() const
    {
        return (impl->m_mode == ID_MODE_FOLD) ? 64 : 220;
    }

    bool CMainNavigationWidget::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        switch (nEventID)
        {
        case tkb::EVT_PUSH_BUTTON_CLICKED:
            {
                if (nSenderID > 0)
                {
                    deliverEvent(tkb::EVT_NAVIGATION_BTN_CLICKED, nSenderID, 0, qsParam, this);
                    return true;
                }
            }
            break;

        default:
            break;
        }
        return tkb::CWidget::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    void CMainNavigationWidget::resetLayout(QSize sz)
    {
        tkb::CWidget::resetLayout(sz);
    }

}
