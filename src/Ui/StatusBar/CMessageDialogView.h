/**
 *  @file    CMessageDialogView.h
 *  @brief   消息中心对话框 QML 内容视图
 *
 *  将原 CMessageDialog 中的 CListWidget/CButtonGroup/CPushButton 内容
 *  迁移为 QML 渲染。CMessageDialog 保留 CCustomDialog 外壳负责模态/无边框/拖拽，
 *  内容区由 CMessageDialogView（CQmlWidget）渲染 MessageDialogView.qml。
 */

#ifndef __TKC_UI_STATUSBAR_CMESSAGEDIALOGVIEW_H__
#define __TKC_UI_STATUSBAR_CMESSAGEDIALOGVIEW_H__

#include <Qml/BaseQml/CQmlWidget.h>
#include <UiResource/CThemeDef.h>

namespace tkc
{
    struct NotificationItem;

    /************************************************************************/
    /* CMessageDialogModel — 暴露消息列表/过滤/操作到 QML                  */
    /************************************************************************/
    class DLL_TRANS_STATUSBAR CMessageDialogModel : public QObject
    {
        Q_OBJECT

        Q_PROPERTY(QVariantList notifications READ notifications NOTIFY notificationsChanged)
        Q_PROPERTY(int currentFilter READ currentFilter NOTIFY filterChanged)

    public:
        explicit CMessageDialogModel(QObject* pParent = nullptr);
        ~CMessageDialogModel();

        // ── QML 属性 ──
        QVariantList notifications() const;
        int currentFilter() const;

        // ── 外部接口 ──
        void setNotifications(const QList<NotificationItem>& notifications);

        // ── QML 可调用 ──
        Q_INVOKABLE void setFilter(int filter);
        Q_INVOKABLE void copyAll();
        Q_INVOKABLE void clearAll();
        Q_INVOKABLE void copyItem(int index);
        Q_INVOKABLE QVariantList allNotifications() const;

    signals:
        void notificationsChanged();
        void filterChanged();
        void closeRequested();

    private:
        QList<NotificationItem>  m_vNotifications;
        int                      m_nFilter;   // -1=all, 0=init, 1=quote, 2=trade, 3=system

        QVariantList buildFilteredList() const;
        static QString categoryText(int category);
        static QString severityColorName(int severity);
    };

    /************************************************************************/
    /* CMessageDialogView — 消息中心 QML 内容宿主                           */
    /************************************************************************/
    class DLL_TRANS_STATUSBAR CMessageDialogView : public tkb::CQmlWidget
    {
        Q_OBJECT

    public:
        explicit CMessageDialogView(QWidget* pParent = nullptr);
        virtual ~CMessageDialogView();

        void setNotifications(const QList<NotificationItem>& notifications);

        CMessageDialogModel* model() const { return m_pModel; }

    protected:
        QUrl qmlSource() const override;
        void registerContext(QQmlContext* ctx) override;

    private:
        CMessageDialogModel*    m_pModel;
    };

} // namespace tkc

#endif // __TKC_UI_STATUSBAR_CMESSAGEDIALOGVIEW_H__
