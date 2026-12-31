/**
 *  @file    CMainNavView.cpp
 *  @brief   主导航栏 QML 视图实现 - 深色科技风
 *  @author  hxp
 *  @since   2023-08-29
 *
 *  重构说明（2026-12-21）：
 *    - 由 QPainter 自绘改为 QML 声明式渲染
 *    - 菜单数据通过 CNavModel 暴露到 QML context
 *    - 点击事件由 QML → navModel.navClicked(menuID) → C++ deliverEvent
 *    - 折叠/展开动画由 QML Behavior on width 驱动（150ms OutCubic）
 */

#include "CMainNavView.h"
#include <UiResource/CThemeManager.h>
#include <UiEvent/eventDef.h>
#include <QtWidgets/qtooltip.h>
#include <QtCore/qbuffer.h>

using namespace tkb;

namespace tkc
{
    /************************************************************************/
    /* 导航菜单定义                                                         */
    /************************************************************************/
    static const r_int32 NAV_WIDTH_COLLAPSE = 64;
    static const r_int32 NAV_WIDTH_EXPAND   = 220;

    /************************************************************************/
    /* class CNavModel                                                      */
    /************************************************************************/
    CNavModel::CNavModel(QObject* pParent)
        : QObject(pParent)
        , m_nActiveMenuID(-1)
    {
        buildMenus();
    }

    CNavModel::~CNavModel()
    {
    }

    void CNavModel::buildMenus()
    {
        // 顶部导航：首页 → 行情 → 交易 → 策略 → AI → 工具
        // 注意：QML Image 组件需要 qrc: 前缀路径
        m_vMenus.append(SMenuItem{ tkb::G_ID_HOME,    QStringLiteral("首页"), QStringLiteral("qrc:/btn_main_menu/image/svg/MainMenu/tk_img_mainmenu_home.svg") });
        m_vMenus.append(SMenuItem{ tkb::G_ID_QUOTE,   QStringLiteral("行情"), QStringLiteral("qrc:/btn_main_menu/image/svg/MainMenu/tk_img_mainmenu_quote.svg") });
        m_vMenus.append(SMenuItem{ tkb::G_ID_TRADE,   QStringLiteral("交易"), QStringLiteral("qrc:/btn_main_menu/image/svg/MainMenu/tk_img_mainmenu_trade.svg") });
        m_vMenus.append(SMenuItem{ tkb::G_ID_STATEGY, QStringLiteral("策略"), QStringLiteral("qrc:/btn_main_menu/image/svg/MainMenu/tk_img_mainmenu_strategy.svg") });
        m_vMenus.append(SMenuItem{ tkb::G_ID_AI,      QStringLiteral("AI"),   QStringLiteral("qrc:/btn_main_menu/image/svg/MainMenu/tk_img_mainmenu_ai.svg") });
        m_vMenus.append(SMenuItem{ tkb::G_ID_TOOLS,   QStringLiteral("工具"), QStringLiteral("qrc:/btn_main_menu/image/svg/MainMenu/tk_img_mainmenu_tool.svg") });

        // 底部固定：个人中心、设置
        m_vBottomMenus.append(SMenuItem{ tkb::G_ID_PROFILE, QStringLiteral("个人中心"), QStringLiteral("qrc:/btn_main_menu/image/svg/MainMenu/tk_img_mainmenu_profile.svg") });
        m_vBottomMenus.append(SMenuItem{ tkb::G_ID_SETTING, QStringLiteral("设置"),    QStringLiteral("qrc:/btn_main_menu/image/svg/MainMenu/tk_img_mainmenu_setting.svg") });

        emit menusChanged();
    }

    QVariantList CNavModel::menus() const
    {
        QVariantList vList;
        for (r_int32 nIndex = 0; nIndex < m_vMenus.size(); ++nIndex)
        {
            const SMenuItem& item = m_vMenus[nIndex];
            vList.append(QVariantMap{
                { QStringLiteral("menuID"),    item.m_nID },
                { QStringLiteral("name"),      item.m_qsName },
                { QStringLiteral("iconPath"),  item.m_qsIconPath },
            });
        }
        return vList;
    }

    QVariantList CNavModel::bottomMenus() const
    {
        QVariantList vList;
        for (r_int32 nIndex = 0; nIndex < m_vBottomMenus.size(); ++nIndex)
        {
            const SMenuItem& item = m_vBottomMenus[nIndex];
            vList.append(QVariantMap{
                { QStringLiteral("menuID"),    item.m_nID },
                { QStringLiteral("name"),      item.m_qsName },
                { QStringLiteral("iconPath"),  item.m_qsIconPath },
            });
        }
        return vList;
    }

    r_int32 CNavModel::activeMenu() const
    {
        return m_nActiveMenuID;
    }

    void CNavModel::setActiveMenu(r_int32 nMenuID)
    {
        if (m_nActiveMenuID == nMenuID)
            return;

        m_nActiveMenuID = nMenuID;
        emit activeMenuChanged();
    }

    void CNavModel::setBadgeCount(r_int32 nMenuID, r_int32 nCount)
    {
        m_badgeMap[nMenuID] = nCount;
        emit badgeChanged(nMenuID, nCount);
    }

    r_int32 CNavModel::badgeCount(r_int32 nMenuID) const
    {
        return m_badgeMap.value(nMenuID, 0);
    }

    void CNavModel::onNavClicked(r_int32 nMenuID)
    {
        emit navClicked(nMenuID);
    }

    void CNavModel::showTooltip(const QString& qsText, r_int32 nGlobalX, r_int32 nGlobalY)
    {
        // 偏移到鼠标右下方，避免遮挡按钮
        QToolTip::showText(QPoint(nGlobalX + 5, nGlobalY + 5), qsText);
    }

    void CNavModel::hideTooltip()
    {
        QToolTip::hideText();
    }

    QString CNavModel::iconUrl(r_int32 nMenuID, bool bActive) const
    {
        // 查找菜单项的 SVG 路径
        QString qsIconPath;
        for (r_int32 i = 0; i < m_vMenus.size(); ++i)
        {
            if (m_vMenus[i].m_nID == nMenuID)
            {
                qsIconPath = m_vMenus[i].m_qsIconPath;
                break;
            }
        }
        if (qsIconPath.isEmpty())
        {
            for (r_int32 i = 0; i < m_vBottomMenus.size(); ++i)
            {
                if (m_vBottomMenus[i].m_nID == nMenuID)
                {
                    qsIconPath = m_vBottomMenus[i].m_qsIconPath;
                    break;
                }
            }
        }
        if (qsIconPath.isEmpty())
            return QStringLiteral("");

        // qrc:/ 转换为 :/ 文件路径
        QString qsFilePath = qsIconPath;
        qsFilePath.replace(QStringLiteral("qrc:"), QStringLiteral(":"));

        // 用 CThemeManager 渲染带色 pixmap
        const QPixmap* pPixmap = tkb::CThemeManager::instance()->getSvgPixmap(qsFilePath, bActive ? CLR_Nav_Indicator : CLR_TXT_Normal);
        if (!pPixmap || pPixmap->isNull())
            return QStringLiteral("");

        // 转为 data URL 供 QML Image 使用
        QByteArray baData;
        QBuffer buffer(&baData);
        buffer.open(QIODevice::WriteOnly);
        pPixmap->scaled(64, 64, Qt::KeepAspectRatio, Qt::SmoothTransformation).save(&buffer, "PNG");
        return QStringLiteral("data:image/png;base64,%1").arg(QString::fromLatin1(baData.toBase64()));
    }

    /************************************************************************/
    /* class CMainNavView                                                   */
    /************************************************************************/
    CMainNavView::CMainNavView(QWidget* pParent /*= nullptr*/)
        : CQmlWidget(pParent)
        , m_pNavModel(nullptr)
        , m_eMode(ID_MODE_FOLD)
    {
        setObjectName(QStringLiteral("main_nav_view"));

        m_pNavModel = new CNavModel(this);

        // QML 点击 → deliverEvent 转发到父级事件链
        connect(m_pNavModel, &CNavModel::navClicked, this, [this](r_int32 nMenuID) {
            deliverEvent(tkb::EVT_NAVIGATION_BTN_CLICKED, nMenuID, 0, QStringLiteral(""), this);
        });

        // 初始折叠态宽度
        setFixedWidth(NAV_WIDTH_COLLAPSE);

        loadQml();
    }

    CMainNavView::~CMainNavView()
    {
    }

    QUrl CMainNavView::qmlSource() const
    {
        return QUrl(QStringLiteral("qrc:/uimain/qml/MainNavView.qml"));
    }

    void CMainNavView::registerContext(QQmlContext* ctx)
    {
        ctx->setContextProperty(QStringLiteral("navModel"), m_pNavModel);
    }

    void CMainNavView::setActiveMenu(r_int32 nMenuID)
    {
        m_pNavModel->setActiveMenu(nMenuID);
    }

    void CMainNavView::toggleExpand()
    {
        if (m_eMode == ID_MODE_FOLD)
        {
            m_eMode = ID_MODE_UNFOLD;
        }
        else
        {
            m_eMode = ID_MODE_FOLD;
        }

        r_int32 nTargetWidth = (m_eMode == ID_MODE_FOLD) ? NAV_WIDTH_COLLAPSE : NAV_WIDTH_EXPAND;

        // 调用 QML 端动画函数
        QObject* pRoot = rootObject();
        if (pRoot)
        {
            QMetaObject::invokeMethod(pRoot, "animateWidth",
                Q_ARG(int, nTargetWidth));
        }

        // 同步更新 C++ widget 宽度约束
        setFixedWidth(nTargetWidth);
    }

    r_int32 CMainNavView::navWidth() const
    {
        return (m_eMode == ID_MODE_FOLD) ? NAV_WIDTH_COLLAPSE : NAV_WIDTH_EXPAND;
    }

    void CMainNavView::setBadgeCount(r_int32 nMenuID, r_int32 nCount)
    {
        m_pNavModel->setBadgeCount(nMenuID, nCount);
    }

    r_int32 CMainNavView::badgeCount(r_int32 nMenuID) const
    {
        return m_pNavModel->badgeCount(nMenuID);
    }

    bool CMainNavView::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        // QML 版导航栏：点击事件由 QML → navModel.onNavClicked → deliverEvent 处理，
        // handleEvent 仅保留用于外部事件路由扩展。
        return tkb::CEventWidgetT<QQuickWidget>::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

} // namespace tkc
