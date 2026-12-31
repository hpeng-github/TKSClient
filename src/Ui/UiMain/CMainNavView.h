/**
 *  @file    CMainNavView.h
 *  @brief   主导航栏 QML 视图 - 深色科技风
 *  @author  hxp
 *  @since   2023-08-29
 *
 *  重构说明（2026-12-21）：
 *    - 由 CMainNavigationWidget（QPainter 实现）重构为 CMainNavView（QML 实现）
 *    - 继承 CQmlWidget，渲染逻辑由 MainNavView.qml 接管
 *    - CNavModel 暴露菜单列表 / 激活项 / 徽标计数到 QML
 *    - 折叠/展开动画由 QML Behavior on width 驱动
 */

#ifndef __TKC_UI_UIMAIN_CMAINNAVVIEW_H__
#define __TKC_UI_UIMAIN_CMAINNAVVIEW_H__

#include <Qml/BaseQml/CQmlWidget.h>
#include <QtCore/qvariantlist.h>
#include <QtCore/qhash.h>

namespace tkc
{

    /************************************************************************/
    /* CNavModel — 暴露导航菜单数据到 QML                                  */
    /************************************************************************/
    class DLL_TRANS_UIMAIN CNavModel : public QObject
    {
        Q_OBJECT
        Q_PROPERTY(QVariantList menus READ menus NOTIFY menusChanged)
        Q_PROPERTY(QVariantList bottomMenus READ bottomMenus NOTIFY menusChanged)
        Q_PROPERTY(r_int32 activeMenu READ activeMenu NOTIFY activeMenuChanged)

    public:
        struct SMenuItem
        {
            r_int32     m_nID;
            QString     m_qsName;
            QString     m_qsIconPath;
        };

        explicit CNavModel(QObject* pParent = nullptr);
        ~CNavModel();

        QVariantList menus() const;
        QVariantList bottomMenus() const;
        r_int32 activeMenu() const;

        void setActiveMenu(r_int32 nMenuID);
        void setBadgeCount(r_int32 nMenuID, r_int32 nCount);
        Q_INVOKABLE r_int32 badgeCount(r_int32 nMenuID) const;

        /** QML 点击回调（Q_INVOKABLE 供 QML 调用） */
        Q_INVOKABLE void onNavClicked(r_int32 nMenuID);

        /** QML hover 回调 — 用原生 QToolTip 显示（QQuickWidget 会裁剪 QML 弹出层） */
        Q_INVOKABLE void showTooltip(const QString& qsText, r_int32 nGlobalX, r_int32 nGlobalY);
        Q_INVOKABLE void hideTooltip();

        /** 根据菜单 ID 和选中状态返回带色图标的 data URL（供 QML Image source 使用） */
        Q_INVOKABLE QString iconUrl(r_int32 nMenuID, bool bActive) const;

    signals:
        void menusChanged();
        void activeMenuChanged();
        void badgeChanged(r_int32 nMenuID, r_int32 nCount);
        void navClicked(r_int32 nMenuID);

    private:
        void buildMenus();

        QList<SMenuItem>        m_vMenus;
        QList<SMenuItem>        m_vBottomMenus;
        QHash<r_int32, r_int32> m_badgeMap;

        r_int32                 m_nActiveMenuID;
    };

    /************************************************************************/
    /* CMainNavView — QML 导航栏宿主控件                                    */
    /************************************************************************/
    class DLL_TRANS_UIMAIN CMainNavView : public tkb::CQmlWidget
    {
        Q_OBJECT

    public:
        enum Mode
        {
            ID_MODE_UNFOLD = 0, // 展开
            ID_MODE_FOLD,       // 收起
        };

        explicit CMainNavView(QWidget* pParent = nullptr);
        virtual ~CMainNavView();

        /** 设置当前激活的导航菜单项 */
        void setActiveMenu(r_int32 nMenuID);

        /** 切换折叠/展开状态（带平滑动画） */
        void toggleExpand();

        /** 获取当前目标宽度（折叠态或展开态） */
        r_int32 navWidth() const;

        void setBadgeCount(r_int32 nMenuID, r_int32 nCount);
        r_int32 badgeCount(r_int32 nMenuID) const;

    protected:
        QUrl qmlSource() const override;
        void registerContext(QQmlContext* ctx) override;

        bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;

    private:
        CNavModel*      m_pNavModel;
        Mode            m_eMode;
    }; // class CMainNavView
} // namespace tkc
#endif // __TKC_UI_UIMAIN_CMAINNAVVIEW_H__
