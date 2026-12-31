/**
 *  @file    CMessageDialogView.cpp
 *  @brief   消息中心对话框 QML 内容视图实现
 */

#include "stdafx_ui.h"
#include "CMessageDialogView.h"
#include "CStatusBarView.h"
#include <Client/ClientManager/CClientManager.h>
#include <UiResource/CThemeManager.h>
#include <QtGui/QClipboard>
#include <QtWidgets/QApplication>

namespace tkc
{
    /************************************************************************/
    /* class CMessageDialogModel                                            */
    /************************************************************************/
    CMessageDialogModel::CMessageDialogModel(QObject* pParent)
        : QObject(pParent)
        , m_nFilter(-1)
    {
    }

    CMessageDialogModel::~CMessageDialogModel()
    {
    }

    QVariantList CMessageDialogModel::notifications() const
    {
        return buildFilteredList();
    }

    int CMessageDialogModel::currentFilter() const
    {
        return m_nFilter;
    }

    void CMessageDialogModel::setNotifications(const QList<NotificationItem>& notifications)
    {
        m_vNotifications = notifications;
        emit notificationsChanged();
    }

    void CMessageDialogModel::setFilter(int filter)
    {
        if (m_nFilter == filter)
            return;
        m_nFilter = filter;
        emit filterChanged();
        emit notificationsChanged();
    }

    void CMessageDialogModel::copyAll()
    {
        QStringList lines;
        for (r_int32 i = m_vNotifications.size() - 1; i >= 0; --i)
        {
            const NotificationItem& item = m_vNotifications[i];
            if (m_nFilter >= 0 && item.m_nCategory != m_nFilter)
                continue;
            lines << QStringLiteral("[%1] [%2] %3")
                .arg(item.m_time.toString("yyyy-MM-dd HH:mm:ss"))
                .arg(categoryText(item.m_nCategory))
                .arg(item.m_qsText);
        }
        QApplication::clipboard()->setText(lines.join("\n"));
    }

    void CMessageDialogModel::clearAll()
    {
        m_vNotifications.clear();
        emit notificationsChanged();
    }

    void CMessageDialogModel::copyItem(int index)
    {
        // index 对应 filteredList 中的位置（倒序）
        QVariantList vList = buildFilteredList();
        if (index < 0 || index >= vList.size())
            return;
        QVariantMap item = vList[index].toMap();
        QString qsText = QStringLiteral("[%1] [%2] %3")
            .arg(item.value("time").toString())
            .arg(item.value("categoryText").toString())
            .arg(item.value("text").toString());
        QApplication::clipboard()->setText(qsText);
    }

    QVariantList CMessageDialogModel::allNotifications() const
    {
        return buildFilteredList();
    }

    QVariantList CMessageDialogModel::buildFilteredList() const
    {
        QVariantList vList;
        for (r_int32 i = m_vNotifications.size() - 1; i >= 0; --i)
        {
            const NotificationItem& item = m_vNotifications[i];
            if (m_nFilter >= 0 && item.m_nCategory != m_nFilter)
                continue;

            vList.append(QVariantMap{
                { QStringLiteral("text"),           item.m_qsText },
                { QStringLiteral("category"),       item.m_nCategory },
                { QStringLiteral("categoryText"),   categoryText(item.m_nCategory) },
                { QStringLiteral("time"),           item.m_time.toString("HH:mm:ss") },
                { QStringLiteral("fullTime"),       item.m_time.toString("yyyy-MM-dd HH:mm:ss") },
                { QStringLiteral("severity"),       item.m_nSeverity },
                { QStringLiteral("severityColor"),  severityColorName(item.m_nSeverity) },
            });
        }
        return vList;
    }

    QString CMessageDialogModel::categoryText(int category)
    {
        switch (category)
        {
        case tksc::MSG_CAT_INIT:   return QStringLiteral("初始化");
        case tksc::MSG_CAT_QUOTE:  return QStringLiteral("行情");
        case tksc::MSG_CAT_TRADE:  return QStringLiteral("交易");
        case tksc::MSG_CAT_SYSTEM: return QStringLiteral("系统");
        default:                   return QStringLiteral("提示");
        }
    }

    QString CMessageDialogModel::severityColorName(int severity)
    {
        if (severity == NOTIF_SEVERITY_ERROR)
            return QStringLiteral("CLR_StatusDanger");
        if (severity == NOTIF_SEVERITY_WARN)
            return QStringLiteral("CLR_PrimaryNormal");
        return QStringLiteral("CLR_TXT_Normal");
    }

    /************************************************************************/
    /* class CMessageDialogView                                             */
    /************************************************************************/
    CMessageDialogView::CMessageDialogView(QWidget* pParent)
        : CQmlWidget(pParent)
        , m_pModel(nullptr)
    {
        setObjectName(QStringLiteral("message_dialog_view"));
        m_pModel = new CMessageDialogModel(this);
        loadQml();
    }

    CMessageDialogView::~CMessageDialogView()
    {
    }

    QUrl CMessageDialogView::qmlSource() const
    {
        return QUrl(QStringLiteral("qrc:/statusbar/qml/MessageDialogView.qml"));
    }

    void CMessageDialogView::registerContext(QQmlContext* ctx)
    {
        ctx->setContextProperty(QStringLiteral("dialogModel"), m_pModel);
    }

    void CMessageDialogView::setNotifications(const QList<NotificationItem>& notifications)
    {
        m_pModel->setNotifications(notifications);
    }

} // namespace tkc
