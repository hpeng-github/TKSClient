#include "CLoginDialogStructs.h"
#include <QWidget/BaseWidget/CLabel.h>
#include <QWidget/BaseWidget/CListWidget.h>
#include <QWidget/BaseWidget/CListWidgetItem.h>
#include <QWidget/BaseWidget/CScrollBar.h>
#include <QWidget/BaseWidget/CPushButton.h>
#include <QWidget/BaseWidget/CWidgetList.h>

namespace tkc
{
    enum
    {
        ID_BUTTON_DELETE_USER = 0,
    };

    /************************************************************************/
    /* class CLoginUserItem                                                 */
    /************************************************************************/
    CLoginUserItem::CLoginUserItem(QWidget* parent /*= nullptr*/)
        : tkb::CWidget("loginuser_item", parent)
        , m_bMousePress(false)
        , m_pUserName(nullptr)
        , m_pBtnDelete(nullptr)
    {
        createUi();
    }

    CLoginUserItem::~CLoginUserItem()
    {

    }

    void CLoginUserItem::createUi()
    {
        // 行背景透明，由下拉列表样式表统一绘制浅色背景，避免深色主题下盖住列表底色
        setBackgroundColor(tkb::CLR_NONE);

        tkb::CWidgetList* pMainList = new tkb::CWidgetList(Qt::Horizontal, this);
        if (nullptr != pMainList)
        {
            pMainList->setSpacing(0);
            pMainList->setMargin(8, 0, 0, 0);

            m_pUserName = new tkb::CLabel(pMainList);
            m_pUserName->setWordWrap(true);
            m_pUserName->setFixedWidth(160);
            m_pUserName->setStyleSheet("color: #1F2937;");

            tkb::CWidgetList* pBtnWidgetList = new tkb::CWidgetList(Qt::Horizontal, pMainList);
            pBtnWidgetList->setMargin(0, 0, 4, 0);
            pBtnWidgetList->setFixedWidth(21);
            m_pBtnDelete = new tkb::CPushButton(ID_BUTTON_DELETE_USER, "img_tab_header_close", pBtnWidgetList);
            m_pBtnDelete->setFixedWidth(17);
            pBtnWidgetList->addFixedWidget(m_pBtnDelete);

            pMainList->addFixedWidget(m_pUserName, tkb::WAC_FILL, true);
            pMainList->addStretchSpace(1);
            pMainList->addFixedWidget(pBtnWidgetList, tkb::WAC_FILL, true);
        }
        this->setInnerStretchWidget(pMainList);
    }

    void CLoginUserItem::removeUser()
    {
        if (nullptr != m_pUserName)
        {
            emit sigRemoveUser(m_pUserName->text());
        }
    }

    void CLoginUserItem::setUserName(const QString& qsUser)
    {
        if (nullptr != m_pUserName)
        {
            m_pUserName->setText(qsUser);
        }
    }

    QString CLoginUserItem::getUserName()
    {
        if (nullptr != m_pUserName)
        {
            return m_pUserName->text();
        }
        return "";
    }

    void CLoginUserItem::mousePressEvent(QMouseEvent* e)
    {
        if (Qt::LeftButton == e->button())
        {
            m_bMousePress = true;
        }
    }

    void CLoginUserItem::mouseReleaseEvent(QMouseEvent* e)
    {
        if (m_bMousePress && nullptr != m_pUserName)
        {
            m_bMousePress = false;
            emit sigCheckedUser(m_pUserName->text());
        }
    }

    bool CLoginUserItem::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        switch (nEventID)
        {
        /*case XP::EVT_PUSH_BUTTON_CLICKED:
            {
                if (nSenderID == ID_BUTTON_DELETE_USER)
                {
                    removeUser();
                }
            }
            return true;*/

        default:
            return tkb::CWidget::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
        }
    }


    /************************************************************************/
    /* class CUserLoginComboBox                                             */
    /************************************************************************/
    CUserLoginComboBox::CUserLoginComboBox(r_int32 nID, QWidget* parent /*= nullptr*/)
        : tkb::CComboBox(nID, parent)
    {
        removeView();
        m_pListWidget = new tkb::CListWidget();
        m_pListWidget->setResizeMode(QListView::Adjust);
        m_pListWidget->setVerticalScrollBar(new tkb::CScrollBar(Qt::Vertical, Qt::Vertical, this));
        m_pListWidget->setHorizontalScrollBar(new tkb::CScrollBar(Qt::Horizontal, Qt::Horizontal, this));
        m_pListView = m_pListWidget;
        m_pListView->setStyleSheet(QString("QListView::item {height: 27px;}"));
        setModel(m_pListWidget->model());
        setView(m_pListWidget);
    }

    CUserLoginComboBox::~CUserLoginComboBox()
    {

    }

    void CUserLoginComboBox::hidePopup()
    {
        tkb::CComboBox::hidePopup();
        m_pListWidget->scrollToTop();
    }

    void CUserLoginComboBox::setListViewIndex(r_int32 nIndex)
    {

    }

    void CUserLoginComboBox::addListViewItem(const QString& qsUser, const QVariant& userData /*= QVariant()*/)
    {
        CLoginUserItem* pUserItem = new CLoginUserItem();
        tkb::CListWidgetItem* pListItem = new tkb::CListWidgetItem(QString(), m_pListWidget);
        if (nullptr != pUserItem && nullptr != pListItem)
        {
            pUserItem->setUserName(qsUser);

            connect(pUserItem, SIGNAL(sigCheckedUser(QString)), this, SLOT(slotCheckedUser(QString)));
            connect(pUserItem, SIGNAL(sigRemoveUser(QString)), this, SLOT(slotRemoveUser(QString)));

            m_pListWidget->setItemWidget(pListItem, pUserItem);
        }
    }

    tkb::CListWidget* CUserLoginComboBox::listWidget() const
    {
        return m_pListWidget;
    }

    void CUserLoginComboBox::slotCheckedUser(const QString& qsUser)
    {
        hidePopup();
        setCurrentText(qsUser);
    }

    void CUserLoginComboBox::slotRemoveUser(const QString& qsUser)
    {
        r_int32 nListCount = m_pListWidget->count();
        for (r_int32 nIndex = 0; nIndex < nListCount; ++nIndex)
        {
            tkb::CListWidgetItem* ptrItem = static_cast<tkb::CListWidgetItem*>(m_pListWidget->item(nIndex));
            if (nullptr == ptrItem)
            {
                continue;
            }

            CLoginUserItem* pUserItem = (CLoginUserItem*)(m_pListWidget->itemWidget(ptrItem));
            if (nullptr != pUserItem && qsUser == pUserItem->getUserName())
            {
                //deliverEvent(TC_EVT_USER_LOGIN_DELETE_FINISH, -1, -1, qsUser);
                m_pListWidget->takeItem(nIndex);
                delete ptrItem;
            }
        }
    }

    void CUserLoginComboBox::wheelEvent(QWheelEvent* e)
    {
        tkb::CComboBox::wheelEvent(e);
    }

    void CUserLoginComboBox::mousePressEvent(QMouseEvent* e)
    {
        CComboBox::mousePressEvent(e);
        e->accept();
    }

    void CUserLoginComboBox::scaleChanged()
    {

    }

    void CUserLoginComboBox::themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd)
    {

    }
}