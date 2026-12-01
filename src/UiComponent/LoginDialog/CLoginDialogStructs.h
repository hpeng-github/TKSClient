#ifndef __TKC_LOGINDIALOG_CLOGINDIALOGSTRUCTS_H__
#define __TKC_LOGINDIALOG_CLOGINDIALOGSTRUCTS_H__

#include <QWidget/BaseWidget/CWidget.h>
#include <QWidget/BaseWidget/CComboBox.h>

namespace tkb
{
    class CPushButton;
}

namespace tkc
{
    /*
     * 用户item
    **/
    class CLoginUserItem : public tkb::CWidget
    {
        Q_OBJECT
    public:
        CLoginUserItem(QWidget* parent = nullptr);
        ~CLoginUserItem();

        void removeUser();
        void setUserName(const QString& qsUser);
        QString getUserName();

    Q_SIGNALS:
        void sigRemoveUser(const QString& qsUser);
        void sigCheckedUser(const QString& qsUser);

    protected:
        void mousePressEvent(QMouseEvent* e);
        void mouseReleaseEvent(QMouseEvent* e);

    protected:
        virtual bool handleEvent(int nEventID, int nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;

        void createUi();

        bool                                m_bMousePress;
        QLabel*                             m_pUserName;
        tkb::CPushButton*                   m_pBtnDelete;
    };


    /*
     * 用户选择框
    **/
    class CUserLoginComboBox : public tkb::CComboBox
    {
        Q_OBJECT
    public:
        CUserLoginComboBox(int nID, QWidget* parent = nullptr);
        virtual ~CUserLoginComboBox();

        void hidePopup();
        void setListViewIndex(int nIndex);
        void addListViewItem(const QString& qsUser, const QVariant& userData = QVariant());

        QListWidget* listWidget() const;

    public Q_SLOTS:
        void slotCheckedUser(const QString& qsUser);
        void slotRemoveUser(const QString& qsUser);

    protected:
        void wheelEvent(QWheelEvent* e);
        void mousePressEvent(QMouseEvent* e);

    protected:
        void scaleChanged();
        void themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd);

        QListWidget*                        m_pListWidget;
    };
}
#endif