#ifndef __TKC_UI_STATUSBAR_CMESSAGEDIALOG_H__
#define __TKC_UI_STATUSBAR_CMESSAGEDIALOG_H__

#include <QWidget/BaseDialog/CCustomDialog.h>
#include <QString>
#include <QDateTime>
#include <QList>
#include <QPoint>

QT_BEGIN_NAMESPACE
class QListWidget;
class QListWidgetItem;
class QLabel;
class QPushButton;
class QButtonGroup;
QT_END_NAMESPACE

namespace tkb
{
    class CPushButton;
}

namespace tkc
{
    struct NotificationItem;

    class DLL_TRANS_STATUSBAR CMessageDialog : public tkb::CCustomDialog
    {
    public:
        CMessageDialog(QWidget* parent = nullptr);
        ~CMessageDialog();

        void setNotifications(const QList<NotificationItem>& notifications);

    protected:
        virtual void resizeEvent(QResizeEvent* e) override;
        virtual void paintEvent(QPaintEvent* e) override;
        virtual void mousePressEvent(QMouseEvent* e) override;
        virtual void mouseMoveEvent(QMouseEvent* e) override;
        virtual void mouseReleaseEvent(QMouseEvent* e) override;
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;
        virtual bool handleButtonClicked(r_int32 nSenderID, r_int32 nIntParam, QString qsParam, void* pParam);

    private:
        void createUi();
        void resetLayout();
        void rebuildList();
        QString formatItem(const NotificationItem& item);
        QString categoryLabel(r_int32 category);
        QColor categoryColor(r_int32 category);
        QColor severityColor(r_int32 severity);
        void onFilterChanged(int nFilter);
        void copyAll();
        void clearAll();

        enum { ID_BTN_CLOSE = 0, ID_BTN_COPY_ALL, ID_BTN_CLEAR, ID_FILTER_ALL = 100, ID_FILTER_INIT, ID_FILTER_QUOTE, ID_FILTER_TRADE, ID_FILTER_SYSTEM };

        tkb::CPushButton*       m_pBtnClose;
        QListWidget*            m_pList;
        QButtonGroup*           m_pFilterGroup;
        r_int32                 m_nFilter;
        bool                    m_bDragging;
        QPoint                  m_dragStartPoint;
        QList<NotificationItem> m_notifications;
    };
}

#endif // __TKC_UI_STATUSBAR_CMESSAGEDIALOG_H__
