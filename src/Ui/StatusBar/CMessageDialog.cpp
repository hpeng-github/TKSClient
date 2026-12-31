#include "stdafx_ui.h"
#include "CMessageDialog.h"
#include "CMessageDialogView.h"
#include "CStatusBarView.h"
#include <UiResource/CThemeDef.h>
#include <UiResource/CThemeManager.h>

namespace tkc
{
    static const r_int32 kDialogW = 820;
    static const r_int32 kDialogH = 560;

    CMessageDialog::CMessageDialog(QWidget* parent)
        : tkb::CCustomDialog(13, 0, "", 15, 38, 15, 38, parent)
        , m_pView(nullptr)
        , m_bDragging(false)
    {
        setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
        setFixedSize(kDialogW, kDialogH);
        const QColor* pClrBg = TK_COLOR(tkb::CLR_Dialog_Bg);
        setBackgroundColor(pClrBg ? *pClrBg : QColor(0xF8, 0xFA, 0xFC));
        setBorderVisible(true);
        setWindowTitle(QStringLiteral("消息中心"));
        createUi();
    }

    CMessageDialog::~CMessageDialog() {}

    void CMessageDialog::createUi()
    {
        m_pView = new CMessageDialogView(this);
        m_pView->setGeometry(1, 1, kDialogW-2, kDialogH-2);

        // QML closeRequested → 关闭对话框
        QObject::connect(m_pView->model(), &CMessageDialogModel::closeRequested,
            this, [this]() { accept(); });
    }

    void CMessageDialog::resetLayout()
    {
        if (m_pView)
            m_pView->setGeometry(1, 1, width()-2, height()-2);
    }

    void CMessageDialog::setNotifications(const QList<NotificationItem>& notifications)
    {
        if (m_pView)
            m_pView->setNotifications(notifications);
    }

    bool CMessageDialog::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        if (nEventID == tkb::EVT_PUSH_BUTTON_CLICKED)
            return handleButtonClicked(nSenderID, (r_int32)uIntParam, qsParam, pParam);
        return tkb::CCustomDialog::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    bool CMessageDialog::handleButtonClicked(r_int32 nSenderID, r_int32, QString, void*)
    {
        if (nSenderID == ID_BTN_CLOSE) { accept(); return true; }
        return false;
    }

    void CMessageDialog::resizeEvent(QResizeEvent* e) { tkb::CCustomDialog::resizeEvent(e); resetLayout(); }
    void CMessageDialog::mousePressEvent(QMouseEvent* e) {
        if (e->button() == Qt::LeftButton) { m_bDragging = true; m_dragStartPoint = e->globalPos() - frameGeometry().topLeft(); e->accept(); return; }
        tkb::CCustomDialog::mousePressEvent(e);
    }
    void CMessageDialog::mouseMoveEvent(QMouseEvent* e) {
        if (m_bDragging && (e->buttons() & Qt::LeftButton)) { move(e->globalPos() - m_dragStartPoint); e->accept(); return; }
        tkb::CCustomDialog::mouseMoveEvent(e);
    }
    void CMessageDialog::mouseReleaseEvent(QMouseEvent* e) {
        if (m_bDragging) { m_bDragging = false; e->accept(); return; }
        tkb::CCustomDialog::mouseReleaseEvent(e);
    }
}
