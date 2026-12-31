#ifndef __TKC_UI_STATUSBAR_CMESSAGEDIALOG_H__
#define __TKC_UI_STATUSBAR_CMESSAGEDIALOG_H__

#include <QWidget/BaseDialog/CCustomDialog.h>

namespace tkc
{
    struct NotificationItem;
    class CMessageDialogView;

    class DLL_TRANS_STATUSBAR CMessageDialog : public tkb::CCustomDialog
    {
    public:
        CMessageDialog(QWidget* parent = nullptr);
        ~CMessageDialog();

        void setNotifications(const QList<NotificationItem>& notifications);

    protected:
        virtual void resizeEvent(QResizeEvent* e) override;
        virtual void mousePressEvent(QMouseEvent* e) override;
        virtual void mouseMoveEvent(QMouseEvent* e) override;
        virtual void mouseReleaseEvent(QMouseEvent* e) override;
        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;
        virtual bool handleButtonClicked(r_int32 nSenderID, r_int32 nIntParam, QString qsParam, void* pParam);

    private:
        void createUi();
        void resetLayout();

        enum { ID_BTN_CLOSE = 0 };

        CMessageDialogView*     m_pView;
        bool                    m_bDragging;
        QPoint                  m_dragStartPoint;
    };
}

#endif // __TKC_UI_STATUSBAR_CMESSAGEDIALOG_H__
