/**
 *  @file    CMainTitleBar.cpp
 *  @brief   顶部标题栏实现 - 深色科技风
 *  @author  hxp
 *  @since   2022-09-10
 *
 *  重构说明（2026-11-11）：
 *    - 移除搜索框（全局搜索将由其他模块统一处理）
 *    - 移除标题栏冗余的设置/个人中心按钮（已在导航栏底部提供）
 *    - 布局精简为：[菜单] [Logo] [应用名] [拖拽区] [最小化] [最大化] [关闭]
 *    - 颜色统一用 TK_COLOR(CLR_xxx) 宏，样式由全局 QSS 接管
 *    - paintEvent 负责背景 + 底部分割线绘制
 */

#include "CMainTitleBar.h"
#include <QtAwesome/QtAwesome.h>
#include <UiResource/CQtAwesomeHelper.h>
#include <QWidget/BaseWidget/CWidgetList.h>
#include <QWidget/BaseWidget/CLabel.h>
#include <UiResource/CThemeManager.h>
#include <QtWidgets/qlabel.h>
#include <QtGui/qpixmap.h>

using namespace tkb;

namespace tkc
{
    /************************************************************************/
    /* class CMainTitleBarPrivate                                           */
    /************************************************************************/
    class CMainTitleBarPrivate
    {
    public:
        CMainTitleBarPrivate(CMainTitleBar* _this)
            : impl(_this)
            , m_pMenuButton(nullptr)
            , m_pMinButton(nullptr)
            , m_pMaxButton(nullptr)
            , m_pCloseButton(nullptr)
        {
        }

        CMainTitleBar*                                       impl;
        QPushButton*                                         m_pMenuButton;
        QPushButton*                                         m_pMinButton;
        QPushButton*                                         m_pMaxButton;
        QPushButton*                                         m_pCloseButton;
    };


    /************************************************************************/
    /* class CMainTitleBar                                                  */
    /************************************************************************/
    CMainTitleBar::CMainTitleBar(QWidget* parent)
        : Super("main_title_bar", parent)
    {
        impl = boost::make_shared<CMainTitleBarPrivate>(this);
        tkb::CQtAwesomeHelper::instance()->init();
        createUi();
    }

    CMainTitleBar::~CMainTitleBar()
    {
    }

    QPushButton* CMainTitleBar::menuButton() const      { return impl->m_pMenuButton; }
    QPushButton* CMainTitleBar::minButton() const       { return impl->m_pMinButton; }
    QPushButton* CMainTitleBar::maxButton() const       { return impl->m_pMaxButton; }
    QPushButton* CMainTitleBar::closeButton() const     { return impl->m_pCloseButton; }

    void CMainTitleBar::paintEvent(QPaintEvent* e)
    {
        tkb::CWidget::paintEvent(e);

        QPainter painter(this);
        painter.save();
        painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
        painter.setPen(Qt::NoPen);

        // 背景 + 底部分割线（半透明更柔和）
        painter.setBrush(TK_CLR(CLR_TitleBar_Base));
        painter.drawRect(rect());

        // Logo 右侧竖分隔线（高16px居中）
        // 位置 = leftMargin(14) + menuBtn(32) + spacing(8) + logo(22) + spacing/2(4) = 80
        r_int32 logoRightX = 80;
        QColor sepColor = TK_CLR(CLR_LINE_SPILTTER);
        sepColor.setAlpha(120);
        painter.setPen(QPen(sepColor, 1));
        painter.drawLine(logoRightX, (height() - 16) / 2, logoRightX, (height() - 16) / 2 + 16);

        // 底部分割线（半透明）
        QColor borderColor = TK_CLR(CLR_TitleBar_Border);
        borderColor.setAlpha(120);
        painter.setPen(QPen(borderColor, 1));
        painter.drawLine(0, height() - 1, width(), height() - 1);

        painter.restore();
    }

    void CMainTitleBar::mousePressEvent(QMouseEvent* e)
    {
        // 忽略事件，让父窗口 CCustomWindow 处理拖动
        e->ignore();
    }

    void CMainTitleBar::resetLayout(QSize sz)
    {
        tkb::CWidget::resetLayout(sz);
    }

    bool CMainTitleBar::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        return tkb::CWidget::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    void CMainTitleBar::createUi()
    {
        // TODO: 尺寸后续补充到 CThemeDef::EThemeMetrics
        const r_int32 TITLE_BAR_HEIGHT = 48;
        const r_int32 TITLE_BTN_SIZE   = 32;
        const r_int32 WIN_BTN_WIDTH    = 40;   // 窗口控制按钮
        const r_int32 WIN_BTN_HEIGHT   = 32;   // 不占满标题栏高度
        const r_int32 ICON_SIZE        = 18;
        const r_int32 ICON_SIZE_WIN    = 12;   // 窗口控制图标
        const r_int32 LOGO_SIZE        = 22;
        const r_int32 SPACING_MD       = 14;
        const r_int32 SPACING_SM       = 8;

        QColor normalColor = TK_CLR(CLR_TXT_Normal);
        QColor hoverColor  = TK_CLR(CLR_TXT_DetailsNormal);

        setFixedHeight(TITLE_BAR_HEIGHT);

        tkb::CWidgetList* pTitleLayout = new tkb::CWidgetList(Qt::Horizontal, this);
        pTitleLayout->setBackgroundColor(tkb::CLR_NONE);  // 透明，让 paintEvent 的 CLR_TitleBar_Base 透出
        pTitleLayout->setMouseEventRule(tkb::MER_IGNORE);  // 空白区域穿透给父窗口，按钮仍正常接收事件
        pTitleLayout->setSpacing(0);
        pTitleLayout->setMargin(SPACING_MD, 0, 0, 0);

        // === 左侧：汉堡菜单 + Logo + 应用名 ===
        impl->m_pMenuButton = new QPushButton(pTitleLayout);
        impl->m_pMenuButton->setObjectName("title_menu_btn");
        impl->m_pMenuButton->setFixedSize(TITLE_BTN_SIZE, TITLE_BTN_SIZE);
        impl->m_pMenuButton->resize(TITLE_BTN_SIZE, TITLE_BTN_SIZE);
        impl->m_pMenuButton->setToolTip("菜单");
        impl->m_pMenuButton->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_bars, QVariantMap{
            {"color",       QVariant::fromValue(normalColor)},
            {"color-active", QVariant::fromValue(hoverColor)},
            {"size",        ICON_SIZE}
        }));
        impl->m_pMenuButton->setIconSize(QSize(ICON_SIZE, ICON_SIZE));
        pTitleLayout->addFixedWidget(impl->m_pMenuButton, tkb::WAC_MIDDLE);

        pTitleLayout->addFixedSpace(SPACING_SM);

        // 应用 Logo
        QLabel* pLogo = new QLabel(pTitleLayout);
        pLogo->setObjectName("app_logo");
        QPixmap logoPix(":/global/image/png/logo.png");
        if (!logoPix.isNull())
        {
            pLogo->setPixmap(logoPix.scaled(LOGO_SIZE, LOGO_SIZE,
                Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }
        pLogo->setFixedSize(LOGO_SIZE, LOGO_SIZE);
        pLogo->resize(LOGO_SIZE, LOGO_SIZE);
        pLogo->setAttribute(Qt::WA_TransparentForMouseEvents);
        pTitleLayout->addFixedWidget(pLogo, tkb::WAC_MIDDLE);

        // Logo 和应用名之间的竖分隔线
        // （paintEvent 中绘制）

        pTitleLayout->addFixedSpace(SPACING_SM);

        // 应用名（精致字体样式）
        tkb::CLabel* pAppTitle = new tkb::CLabel("TradeKScope", pTitleLayout);
        pAppTitle->setObjectName("app_title");
        pAppTitle->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        QFont titleFont = pAppTitle->font();
        titleFont.setPointSize(11);
        titleFont.setLetterSpacing(QFont::AbsoluteSpacing, 1);
        pAppTitle->setFont(titleFont);
        pAppTitle->setFixedWidth(130);
        pAppTitle->resize(130, TITLE_BTN_SIZE);
        pAppTitle->setAttribute(Qt::WA_TransparentForMouseEvents);
        pTitleLayout->addFixedWidget(pAppTitle, tkb::WAC_MIDDLE);

        // 中间弹性拖拽区
        pTitleLayout->addStretchSpace(1);

        // === 右侧：窗口控制按钮（贴边，上对齐） ===
        QString qsWinBtnStyle = QStringLiteral(
            "QPushButton { border: none; border-radius: 4px; background: transparent; }"
            "QPushButton:hover { background: rgba(128,128,128,120); }"
            "QPushButton:pressed { background: rgba(128,128,128,80); }"
        );
        QString qsCloseBtnStyle = QStringLiteral(
            "QPushButton { border: none; border-radius: 4px; background: transparent; }"
            "QPushButton:hover { background: #E04040; }"
            "QPushButton:pressed { background: #C03030; }"
        );

        impl->m_pMinButton = new QPushButton(pTitleLayout);
        impl->m_pMinButton->setObjectName("title_min_btn");
        impl->m_pMinButton->setFixedSize(WIN_BTN_WIDTH, WIN_BTN_HEIGHT);
        impl->m_pMinButton->setToolTip("最小化");
        impl->m_pMinButton->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_minus, QVariantMap{
            {"color", QVariant::fromValue(normalColor)},
            {"color-active", QVariant::fromValue(hoverColor)},
            {"size", ICON_SIZE_WIN}
        }));
        impl->m_pMinButton->setIconSize(QSize(ICON_SIZE_WIN, ICON_SIZE_WIN));
        impl->m_pMinButton->setAttribute(Qt::WA_StyledBackground, true);
        impl->m_pMinButton->setStyleSheet(qsWinBtnStyle);
        pTitleLayout->addFixedWidget(impl->m_pMinButton, tkb::WAC_FORWARD);

        impl->m_pMaxButton = new QPushButton(pTitleLayout);
        impl->m_pMaxButton->setObjectName("title_max_btn");
        impl->m_pMaxButton->setFixedSize(WIN_BTN_WIDTH, WIN_BTN_HEIGHT);
        impl->m_pMaxButton->setToolTip("最大化");
        impl->m_pMaxButton->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_square, QVariantMap{
            {"color", QVariant::fromValue(normalColor)},
            {"color-active", QVariant::fromValue(hoverColor)},
            {"size", ICON_SIZE_WIN}
        }));
        impl->m_pMaxButton->setIconSize(QSize(ICON_SIZE_WIN, ICON_SIZE_WIN));
        impl->m_pMaxButton->setAttribute(Qt::WA_StyledBackground, true);
        impl->m_pMaxButton->setStyleSheet(qsWinBtnStyle);
        pTitleLayout->addFixedWidget(impl->m_pMaxButton, tkb::WAC_FORWARD);

        impl->m_pCloseButton = new QPushButton(pTitleLayout);
        impl->m_pCloseButton->setObjectName("title_close_btn");
        impl->m_pCloseButton->setFixedSize(WIN_BTN_WIDTH, WIN_BTN_HEIGHT);
        impl->m_pCloseButton->setToolTip("关闭");
        impl->m_pCloseButton->setIcon(tkb::CQtAwesomeHelper::instance()->icon(fa::fa_solid, fa::fa_xmark, QVariantMap{
            {"color", QVariant::fromValue(normalColor)},
            {"color-active", QVariant::fromValue(QColor("#ffffff"))},
            {"size", ICON_SIZE_WIN}
        }));
        impl->m_pCloseButton->setIconSize(QSize(ICON_SIZE_WIN, ICON_SIZE_WIN));
        impl->m_pCloseButton->setAttribute(Qt::WA_StyledBackground, true);
        impl->m_pCloseButton->setStyleSheet(qsCloseBtnStyle);
        pTitleLayout->addFixedWidget(impl->m_pCloseButton, tkb::WAC_FORWARD);

        setInnerStretchWidget(pTitleLayout);

        // 菜单按钮 hover
        impl->m_pMenuButton->setAttribute(Qt::WA_StyledBackground, true);
        impl->m_pMenuButton->setStyleSheet(qsWinBtnStyle);
    }
}
