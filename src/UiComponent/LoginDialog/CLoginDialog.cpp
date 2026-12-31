/**
 *  @file    CLoginDialog.cpp
 *  @brief   登录对话框实现
 *  @author  hxp
 *  @since   2022-09-10
 *
 *  重构说明（2026-12-21）：
 *    - 右侧表单由 CLoginView (QML) 渲染
 *    - CLoginDialog 负责窗口圆角 + 背景图 + 拖动 + 关闭按钮
 *    - 登录逻辑：CLoginView → CLoginModel.loginRequested → CLoginDialog.setInitManagerFuc 回调
 */

#include "CLoginDialog.h"
#include "CLoginView.h"
#include <QWidget/BaseWidget/CPushButton.h>
#include <UiResource/CThemeManager.h>

namespace tkc
{
    // 左侧背景图宽度，即右侧内容区的起始位置
    static const r_int32 kPanelLeft = 640;

    // 对话框圆角半径
    static const r_int32 kDialogRadius = 12;

    enum
    {
        ID_BUTTON_CLOSE = 0,
    };

    CLoginDialog::CLoginDialog(
        r_int32 nBorderMargin,
        r_int32 nTitleHeight,
        const char* szImageFile,
        r_int32 nSrcImageX1,
        r_int32 nSrcImageX2,
        r_int32 nSrcImageY1,
        r_int32 nSrcImageY2,
        QWidget* parent
    )
        : tkb::CCustomDialog(nBorderMargin, nTitleHeight, szImageFile, nSrcImageX1, nSrcImageX2, nSrcImageY1, nSrcImageY2, parent)
        , m_funcInitManager(InitManagerFunc())
        , m_pBtnClose(nullptr)
        , m_pLoginView(nullptr)
        , m_bDragging(false)
        , m_dragStartPoint(QPoint())
    {
        setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
        setMinimumSize(700, 500);
        setFixedSize(1060, 605);
        setImageRegion(POS_LEFT, kPanelLeft);
        setBackgroundColor(QColor(248, 250, 252));
        setBorderVisible(false);

        setWindowIcon(QIcon(tkb::CThemeManager::instance()->renderSvg(QStringLiteral(":/global/image/svg/app_logo.svg"), 256)));
        setWindowTitle("kaleidoscope");

        createUi();
    }

    CLoginDialog::~CLoginDialog()
    {
    }

    void CLoginDialog::setInitManagerFuc(const InitManagerFunc& func)
    {
        m_funcInitManager = func;
        if (m_pLoginView)
            m_pLoginView->setInitManagerFunc(func);
    }

    void CLoginDialog::createUi()
    {
        // 关闭按钮（右上角，C++ 控件 — QQuickWidget 无法处理标题栏区域）
        m_pBtnClose = new tkb::CPushButton(ID_BUTTON_CLOSE,
            ":/dialog_login/image/svg/Dialog/tk_img_dialog_close.svg", this);
        m_pBtnClose->setFixedSize(30, 30);
        connect(m_pBtnClose, &tkb::CPushButton::clicked, this, [this]() { reject(); });

        // 右侧表单区：QML 渲染
        m_pLoginView = new CLoginView(this);
        m_pLoginView->setGeometry(kPanelLeft, 0, width() - kPanelLeft, height());

        // QML 登录请求 → accept
        connect(m_pLoginView->loginModel(), &CLoginModel::loginRequested,
            this, [this](const QString& qsUser, const QString& qsPwd) {
                (void)qsPwd;
                if (!m_funcInitManager.empty())
                    m_funcInitManager(qsUser);
                m_pLoginView->loginModel()->setLoggingIn(false);
                accept();
            });

        // QML 关闭请求 → reject
        connect(m_pLoginView->loginModel(), &CLoginModel::closeRequested,
            this, [this]() { reject(); });

        m_pBtnClose->raise();
    }

    void CLoginDialog::paintEvent(QPaintEvent* e)
    {
        tkb::CCustomDialog::paintEvent(e);

        QPainter painter(this);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

        // 右侧内容区圆角裁剪
        QPainterPath clipPath;
        clipPath.addRoundedRect(QRectF(0.5, 0.5, width() - 1, height() - 1), kDialogRadius, kDialogRadius);
        painter.setClipPath(clipPath);
        painter.fillRect(QRect(kPanelLeft, 0, width() - kPanelLeft, height()), QColor(0xF8, 0xFA, 0xFC));
        painter.setClipping(false);

        // 右侧面板描边
        const qreal dLeft = kPanelLeft + 0.5;
        const qreal dTop = 0.5;
        const qreal dRight = width() - 0.5;
        const qreal dBottom = height() - 0.5;
        const qreal dRadius = kDialogRadius;

        QPainterPath borderPath;
        borderPath.moveTo(dLeft, dTop);
        borderPath.lineTo(dRight - dRadius, dTop);
        borderPath.quadTo(dRight, dTop, dRight, dTop + dRadius);
        borderPath.lineTo(dRight, dBottom - dRadius);
        borderPath.quadTo(dRight, dBottom, dRight - dRadius, dBottom);
        borderPath.lineTo(dLeft, dBottom);

        painter.setPen(QPen(QColor(0xD8, 0xDE, 0xE8), 1));
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(borderPath);
    }

    void CLoginDialog::resizeEvent(QResizeEvent* e)
    {
        tkb::CCustomDialog::resizeEvent(e);
        resetLayout(e->size());
    }

    void CLoginDialog::mousePressEvent(QMouseEvent* e)
    {
        if (e->button() == Qt::LeftButton)
        {
            m_bDragging = true;
            m_dragStartPoint = e->globalPos() - frameGeometry().topLeft();
            e->accept();
            return;
        }
        tkb::CCustomDialog::mousePressEvent(e);
    }

    void CLoginDialog::mouseMoveEvent(QMouseEvent* e)
    {
        if (m_bDragging && e->buttons() & Qt::LeftButton)
        {
            move(e->globalPos() - m_dragStartPoint);
            e->accept();
            return;
        }
        tkb::CCustomDialog::mouseMoveEvent(e);
    }

    void CLoginDialog::mouseReleaseEvent(QMouseEvent* e)
    {
        if (m_bDragging)
        {
            m_bDragging = false;
            e->accept();
            return;
        }
        tkb::CCustomDialog::mouseReleaseEvent(e);
    }

    void CLoginDialog::resetLayout(QSize size)
    {
        (void)size;
        if (m_pBtnClose)
        {
            m_pBtnClose->move(width() - 36, 6);
            m_pBtnClose->raise();
        }
        if (m_pLoginView)
        {
            m_pLoginView->setGeometry(kPanelLeft, 0, width() - kPanelLeft, height());
        }
    }
}
