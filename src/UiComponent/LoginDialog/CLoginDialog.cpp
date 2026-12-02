#include "CLoginDialog.h"
#include "CLoginDialogStructs.h"
#include <UiResource/CThemeManager.h>
#include <QtWidgets/qstyleditemdelegate.h>
#include <QWidget/BaseWidget/CCheckBox.h>
#include <QWidget/BaseWidget/CWidget.h>
#include <QWidget/BaseWidget/CPushButton.h>
#include <QWidget/CustomWidget/CBreathingBar.h>
#include <QWidget/CustomWidget/CImageWidget.h>
#include <QWidget/SoftKeyboard/CSoftKeyboardLineEdit.h>
#include <QPainterPath>
#include <QLinearGradient>

namespace tkc
{
    enum
    {
        ID_BUTTON_CLOSE = 0,
        ID_COMBOX_USER,
        ID_IAMGEWIDGET_TK,
        ID_EDIT_PASSWORD,
        ID_BUTTON_LOGIN,
        ID_CHECK_REMEMBER_PWD,
        ID_CHECK_AUTO_LOGIN,
    };

    // 左侧背景图宽度，即右侧内容区的起始位置
    static const r_int32 kPanelLeft = 640;

    // 对话框圆角半径，须与 CCustomDialog 绘制缓存保持一致
    static const r_int32 kDialogRadius = 12;

    /************************************************************************/
    /* class CGradientTextLabel                                             */
    /* 副标题：艺术斜体字 + 横向渐变填充                                    */
    /************************************************************************/
    class CGradientTextLabel : public QWidget
    {
    public:
        CGradientTextLabel(const QString& text, QWidget* parent = nullptr)
            : QWidget(parent)
            , m_text(text)
            , m_nSpacing(2)
        {
            setAttribute(Qt::WA_TransparentForMouseEvents);

            // 艺术字体：Georgia 斜体，衬线、优雅
            QFont font = this->font();
            font.setFamily(QStringLiteral("Georgia"));
            font.setItalic(true);
            font.setPointSize(11);
            setFont(font);

            setFixedHeight(QFontMetrics(font).height() + 6);
        }

    protected:
        void paintEvent(QPaintEvent*) override
        {
            QPainter painter(this);
            painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

            QFontMetrics fm(font());

            // 计算带字间距的总宽度
            r_int32 nTextWidth = 0;
            for (r_int32 i = 0; i < m_text.length(); ++i)
            {
                nTextWidth += fm.horizontalAdvance(m_text[i]);
            }
            nTextWidth += m_nSpacing * qMax(0, m_text.length() - 1);

            r_int32 x = (width() - nTextWidth) / 2;
            r_int32 nBaseline = (height() + fm.ascent() - fm.descent()) / 2;

            // 横向渐变：蓝 → 紫
            QLinearGradient grad(x, 0, x + nTextWidth, 0);
            grad.setColorAt(0.0, QColor(0x3B, 0x82, 0xF6));
            grad.setColorAt(1.0, QColor(0x8B, 0x5C, 0xF6));

            painter.setFont(font());
            for (r_int32 i = 0; i < m_text.length(); ++i)
            {
                QPainterPath path;
                path.addText(x, nBaseline, font(), QString(m_text[i]));
                painter.fillPath(path, grad);
                x += fm.horizontalAdvance(m_text[i]) + m_nSpacing;
            }
        }

    private:
        QString m_text;
        r_int32 m_nSpacing;
    };

    /************************************************************************/
    /* class CLoginDialog                                                   */
    /************************************************************************/
    CLoginDialog::CLoginDialog(
        r_int32 nBorderMargin/* = 13*/,
        r_int32 nTitleHeight/* = 377*/,
        const char* szImageFile/* = ":/dialog_login/image/png/other/img_bg_login_dialog_horizontal.png"*/,
        r_int32 nSrcImageX1/* = 15*/,
        r_int32 nSrcImageX2/* = 38*/,
        r_int32 nSrcImageY1/* = 15*/,
        r_int32 nSrcImageY2/* = 38*/,
        QWidget* parent/* = nullptr*/
    )
        : tkb::CCustomDialog(nBorderMargin, nTitleHeight, szImageFile, nSrcImageX1, nSrcImageX2, nSrcImageY1, nSrcImageY2, parent)
        , m_funcInitManager(InitManagerFunc())
        , m_pBtnClose(nullptr)
        , m_pBtnLogin(nullptr)
        , m_pLogoWidget(nullptr)
        , m_pUserComboBox(nullptr)
        , m_pEditPassword(nullptr)
        , m_pTxtUsernameLabel(nullptr)
        , m_pTxtPasswordLabel(nullptr)
        , m_pTxtForgot(nullptr)
        , m_pTxtRegister(nullptr)
        , m_pChkRememberPwd(nullptr)
        , m_pChkAutoLogin(nullptr)
        , m_bDragging(false)
        , m_dragStartPoint(QPoint())
    {
        // 基类默认带 Qt::Popup，弹窗类型不会出现在任务栏、也无法通过任务栏激活，
        // 这里改成普通无边框对话框，保证任务栏图标与窗口激活正常
        setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
        // 不碰 WA_TranslucentBackground — 基类已设 true，缓存负责绘制圆角与背景
        setMinimumSize(700, 500);
        setFixedSize(1060, 605);
        setImageRegion(POS_LEFT, kPanelLeft);
        setBackgroundColor(QColor(248, 250, 252));      // 浅灰白（右侧面板底色）
        setBorderVisible(false);                        // 外框改由 paintEvent 只描右侧面板

        setWindowIcon(QIcon(QStringLiteral(":/global/image/png/logo.png")));
        setWindowTitle("kaleidoscope");

        createUi();
    }

    CLoginDialog::~CLoginDialog()
    {

    }

    void CLoginDialog::setInitManagerFuc(const InitManagerFunc& func)
    {
        m_funcInitManager = func;
    }

    void CLoginDialog::createUi()
    {
        // 统一控件样式表（现代商务风：浅色面板 + 蓝色主色）
        static const char* kszInputStyleSheet = R"(
            /* ---- 用户名 ComboBox ---- */
            QComboBox#login_dialog_user_combo
            {
                border: 1px solid #E2E8F0;
                border-radius: 10px;
                background-color: #FFFFFF;
                padding: 0px 16px;
            }
            QComboBox#login_dialog_user_combo:hover
            {
                border: 1px solid #CBD5E1;
                background-color: #FFFFFF;
            }
            QComboBox#login_dialog_user_combo:focus
            {
                border: 1px solid #409EFF;
                background-color: #FFFFFF;
            }

            /* ComboBox 内嵌 lineEdit：透明背景，颜色由 QPalette 控制 */
            QLineEdit#login_dialog_user_edit
            {
                border: none;
                background: transparent;
                padding: 0px;
                selection-background-color: #409EFF;
            }

            /* ComboBox 下拉按钮 */
            QComboBox#login_dialog_user_combo::drop-down
            {
                border: none;
                width: 32px;
            }
            QComboBox#login_dialog_user_combo::down-arrow
            {
                image: url(:/dialog_login/image/svg/button/dialog/tk_img_dialog_arrow_down.svg);
                width: 12px;
                height: 8px;
            }

            /* ComboBox 下拉列表 */
            QComboBox QAbstractItemView
            {
                border: 1px solid #E2E8F0;
                border-radius: 10px;
                background-color: #FFFFFF;
                color: #1F2937;
                selection-background-color: #ECF5FF;
                selection-color: #409EFF;
                outline: none;
                padding: 6px;
            }

            /* ---- 密码输入框（与 ComboBox 完全统一） ---- */
            QLineEdit#login_dialog_pwd_edit
            {
                border: 1px solid #E2E8F0;
                border-radius: 10px;
                background-color: #FFFFFF;
                padding: 0px 16px;
                selection-background-color: #409EFF;
            }
            QLineEdit#login_dialog_pwd_edit:hover
            {
                border: 1px solid #CBD5E1;
            }
            QLineEdit#login_dialog_pwd_edit:focus
            {
                border: 1px solid #409EFF;
            }

            /* 禁用状态 */
            QLineEdit#login_dialog_pwd_edit:disabled,
            QComboBox#login_dialog_user_combo:disabled
            {
                color: #94A3B8;
                background-color: #F1F5F9;
                border: 1px solid #E2E8F0;
            }
        )";

        // 关闭按钮（右上角绝对定位）
        m_pBtnClose = new tkb::CPushButton(ID_BUTTON_CLOSE, ":/dialog_login/image/svg/button/dialog/tk_img_dialog_close.svg", this);
        m_pBtnClose->setFixedSize(30, 30);

        // 内容主窗口（完全透明，背景与右侧圆角由 CLoginDialog 自身绘制，
        // 这样右侧面板与对话框圆角天然一体，不会被子控件覆盖成直角或黑底）
        tkb::CWidget* pMainWidget = new tkb::CWidget("login_dialog", this);
        pMainWidget->setBackgroundColor(tkb::CLR_NONE);
        // 空白区域不拦截鼠标按下，事件传递给对话框用于拖动窗口（子控件不受影响）
        pMainWidget->setMouseEventRule(tkb::MER_IGNORE);
        QVBoxLayout* pMainLayout = new QVBoxLayout(pMainWidget);
        pMainLayout->setSpacing(0);
        pMainLayout->setContentsMargins(32, 0, 32, 20);

        // 统一字体（确保输入框字体一致）
        QFont inputFont = pMainWidget->font();
        inputFont.setPointSize(10);

        // 统一文字颜色（两个输入框完全一致）
        const QColor inputTextColor(0x0F, 0x17, 0x2A);      // #0F172A 深石板
        const QColor placeholderColor(0x94, 0xA3, 0xB8);    // #94A3B8 中灰

        // 顶部弹性间距（表单垂直居中）
        pMainLayout->addStretch();

        // Logo（居中）
        m_pLogoWidget = new tkb::CImageWidget(ID_IAMGEWIDGET_TK, ":/global/image/png/logo.png", pMainWidget);
        m_pLogoWidget->setFixedSize(72, 72);
        {
            QHBoxLayout* pLayout = new QHBoxLayout();
            pLayout->addStretch();
            pLayout->addWidget(m_pLogoWidget);
            pLayout->addStretch();
            pMainLayout->addLayout(pLayout);
        }
        pMainLayout->addSpacing(8);

        // 欢迎登录标题（现代商务风：极简清晰）
        {
            QHBoxLayout* pTitleLayout = new QHBoxLayout();
            pTitleLayout->setSpacing(0);

            QLabel* pWelcomeLabel = new QLabel(QStringLiteral("欢迎登录"), pMainWidget);
            QFont welcomeFont = pWelcomeLabel->font();
            welcomeFont.setPointSize(20);
            pWelcomeLabel->setFont(welcomeFont);
            pWelcomeLabel->setStyleSheet("color: #0F172A; font-size: 20pt; letter-spacing: 4px;");

            pTitleLayout->addStretch();
            pTitleLayout->addWidget(pWelcomeLabel);
            pTitleLayout->addStretch();
            pMainLayout->addLayout(pTitleLayout);
        }
        pMainLayout->addSpacing(8);

        // 副标题：艺术斜体 + 蓝紫渐变
        {
            CGradientTextLabel* pSubtitleLabel = new CGradientTextLabel(QStringLiteral("TRADE KALEIDOSCOPE"), pMainWidget);
            QHBoxLayout* pLayout = new QHBoxLayout();
            pLayout->addStretch();
            pLayout->addWidget(pSubtitleLabel);
            pLayout->addStretch();
            pMainLayout->addLayout(pLayout);
        }
        pMainLayout->addSpacing(14);

        // 呼吸条：极细渐隐线条 + 透明度呼吸动画
        {
            tkb::CBreathingBar* pBreathingBar = new tkb::CBreathingBar(pMainWidget);
            QHBoxLayout* pLayout = new QHBoxLayout();
            pLayout->addStretch();
            pLayout->addWidget(pBreathingBar);
            pLayout->addStretch();
            pMainLayout->addLayout(pLayout);
        }
        pMainLayout->addSpacing(36);

        // 用户名标签
        m_pTxtUsernameLabel = new QLabel(QStringLiteral("用户名"), pMainWidget);
        m_pTxtUsernameLabel->setStyleSheet("color: #475569; font-size: 10pt;");
        pMainLayout->addWidget(m_pTxtUsernameLabel);
        pMainLayout->addSpacing(8);

        // 用户名输入框
        m_pUserComboBox = new CUserLoginComboBox(ID_COMBOX_USER, pMainWidget);
        m_pUserComboBox->setObjectName("login_dialog_user_combo");
        m_pUserComboBox->setInputMethodHints(Qt::ImhNone);
        m_pUserComboBox->setEditable(true);
        m_pUserComboBox->setIconSize(QSize(24, 24));
        m_pUserComboBox->setDuplicatesEnabled(false);
        m_pUserComboBox->setFrame(false);
        m_pUserComboBox->setFixedHeight(40);
        m_pUserComboBox->view()->setFrameStyle(QFrame::NoFrame);
        m_pUserComboBox->view()->setLineWidth(0);
        m_pUserComboBox->setItemDelegate(new QStyledItemDelegate(this));
        m_pUserComboBox->lineEdit()->setObjectName("login_dialog_user_edit");
        m_pUserComboBox->lineEdit()->setPlaceholderText("请输入用户名");
        m_pUserComboBox->lineEdit()->setMaxLength(30);
        m_pUserComboBox->lineEdit()->setFont(inputFont);
        pMainLayout->addWidget(m_pUserComboBox);
        pMainLayout->addSpacing(20);

        // 密码标签
        m_pTxtPasswordLabel = new QLabel(QStringLiteral("密码"), pMainWidget);
        m_pTxtPasswordLabel->setStyleSheet("color: #475569; font-size: 10pt;");
        pMainLayout->addWidget(m_pTxtPasswordLabel);
        pMainLayout->addSpacing(8);

        // 密码输入框
        m_pEditPassword = new tkb::CSoftKeyboardLineEdit(ID_EDIT_PASSWORD, tkb::SKT_COMMON, pMainWidget);
        m_pEditPassword->setObjectName("login_dialog_pwd_edit");
        m_pEditPassword->setTextMargins(0, 0, 30, 0);
        m_pEditPassword->setFixedHeight(40);
        m_pEditPassword->setFont(inputFont);
        m_pEditPassword->setPlaceholderText("请输入密码");
        m_pEditPassword->setEchoMode(QLineEdit::Password);
        m_pEditPassword->setAttribute(Qt::WA_InputMethodEnabled, false);
        m_pEditPassword->setSoftKeyboardBtnImage("tc_img_btn_login_pw_softkb_gt");
        m_pEditPassword->setMaxLength(40);
        m_pEditPassword->setEchoEnable(false);
        m_pEditPassword->setColorKey(tkb::CLR_TXT_InvertNormal);
        // 样式表只作用于右上内容区及子控件；CWidget 本身不画背景，避免盖住对话框的浅色面板与圆角
        pMainWidget->setStyleSheet(QString(kszInputStyleSheet));
        {
            QPalette pwdPalette = m_pEditPassword->palette();
            pwdPalette.setColor(QPalette::Normal, QPalette::Text, inputTextColor);
            pwdPalette.setColor(QPalette::Normal, QPalette::PlaceholderText, placeholderColor);
            m_pEditPassword->setPalette(pwdPalette);

            QPalette userPalette = m_pUserComboBox->lineEdit()->palette();
            userPalette.setColor(QPalette::Normal, QPalette::Text, inputTextColor);
            userPalette.setColor(QPalette::Normal, QPalette::PlaceholderText, placeholderColor);
            m_pUserComboBox->lineEdit()->setPalette(userPalette);
        }
        pMainLayout->addWidget(m_pEditPassword);
        pMainLayout->addSpacing(16);

        // 记住密码 / 自动登录
        {
            QHBoxLayout* pChkLayout = new QHBoxLayout();
            pChkLayout->setSpacing(20);
            pChkLayout->setContentsMargins(0, 0, 0, 0);

            QFont chkFont = pMainWidget->font();
            chkFont.setPointSize(10);

            m_pChkRememberPwd = new tkb::CCheckBox(ID_CHECK_REMEMBER_PWD, QStringLiteral("记住密码"), pMainWidget);
            m_pChkRememberPwd->setFont(chkFont);
            m_pChkRememberPwd->setTextColor(QColor(0x33, 0x41, 0x55));

            m_pChkAutoLogin = new tkb::CCheckBox(ID_CHECK_AUTO_LOGIN, QStringLiteral("自动登录"), pMainWidget);
            m_pChkAutoLogin->setFont(chkFont);
            m_pChkAutoLogin->setTextColor(QColor(0x33, 0x41, 0x55));

            pChkLayout->addWidget(m_pChkRememberPwd);
            pChkLayout->addStretch();
            pChkLayout->addWidget(m_pChkAutoLogin);

            pMainLayout->addLayout(pChkLayout);
        }
        pMainLayout->addSpacing(24);

        // 登录按钮
        m_pBtnLogin = new tkb::CPushButton(ID_BUTTON_LOGIN, "", pMainWidget);
        m_pBtnLogin->setObjectName("login_dialog_btn_login");
        m_pBtnLogin->setText("登 录");
        m_pBtnLogin->setDefault(true);
        m_pBtnLogin->setAutoDefault(true);
        m_pBtnLogin->setFixedHeight(44);
        m_pBtnLogin->setRadius(10);
        m_pBtnLogin->setButtonColor(tkb::CPushButton::CButtonColor(
            tkb::CLR_PrimaryNormal,
            tkb::CLR_PrimaryHover,
            tkb::CLR_PrimaryHover,
            tkb::CLR_BasicDisable));
        m_pBtnLogin->setTextColorKey(tkb::CPushButton::CButtonColor(
            tkb::CLR_TXT_InvertNormal,
            tkb::CLR_TXT_InvertNormal,
            tkb::CLR_TXT_InvertNormal,
            tkb::CLR_TXT_DisableNormal));
        pMainLayout->addWidget(m_pBtnLogin);

        // 弹性间距（底部链接靠下）
        pMainLayout->addStretch();

        // 底部链接区域（找回密码 / 注册新用户）
        {
            QHBoxLayout* pLinkLayout = new QHBoxLayout();
            pLinkLayout->setSpacing(10);

            m_pTxtForgot = new QLabel(QStringLiteral("找回密码"), pMainWidget);
            m_pTxtForgot->setStyleSheet("color: #6B7280; font-size: 10pt;");
            m_pTxtForgot->setCursor(Qt::PointingHandCursor);
            pLinkLayout->addWidget(m_pTxtForgot);
            pLinkLayout->addStretch();

            m_pTxtRegister = new QLabel(QStringLiteral("注册新用户"), pMainWidget);
            m_pTxtRegister->setStyleSheet("color: #6B7280; font-size: 10pt;");
            m_pTxtRegister->setCursor(Qt::PointingHandCursor);
            pLinkLayout->addWidget(m_pTxtRegister);

            pMainLayout->addLayout(pLinkLayout);
        }

        setInnerStretchWidget(pMainWidget, kPanelLeft);

        // 显式设置内容控件初始几何位置（右半区）
        pMainWidget->setGeometry(kPanelLeft, 0, width() - kPanelLeft, height());

        // 关闭按钮置于最上层（必须在 setInnerStretchWidget 之后，后者会 setParent 重置 z-order）
        m_pBtnClose->raise();
    }

    bool CLoginDialog::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        switch (nEventID)
        {
        case tkb::EVT_PUSH_BUTTON_CLICKED:
            return handleButtonClicked(nSenderID, uIntParam, qsParam, pParam);

        default:
            return tkb::CCustomDialog::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
        }
    }

    bool CLoginDialog::handleButtonClicked(r_int32 nSenderID, r_int32 uIntParam, QString qsParam, void* pParam)
    {
        switch (nSenderID)
        {
        case ID_BUTTON_CLOSE:
            reject();
            return true;

        case ID_BUTTON_LOGIN:
            {
                if (!m_funcInitManager.empty())
                {
                    QString qsUser = m_pUserComboBox->currentText();
                    m_funcInitManager(qsUser);
                }
                accept();
            }
            return true;

        default:
            return false;
        }
    }

    void CLoginDialog::paintEvent(QPaintEvent* e)
    {
        // 基类绘制：圆角裁剪 + 背景图 + 圆角外边框
        tkb::CCustomDialog::paintEvent(e);

        QPainter painter(this);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);

        // 右侧内容区：扁平浅色底，用整体圆角路径裁剪，右侧上下圆角与外边框完全贴合
        QPainterPath clipPath;
        clipPath.addRoundedRect(QRectF(0.5, 0.5, width() - 1, height() - 1), kDialogRadius, kDialogRadius);
        painter.setClipPath(clipPath);
        painter.fillRect(QRect(kPanelLeft, 0, width() - kPanelLeft, height()), QColor(0xF8, 0xFA, 0xFC));
        painter.setClipping(false);

        // 左右分割线 + 右侧面板描边：左侧直角（分割线本身），右侧上下圆角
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
        // 关闭按钮（右上角绝对定位，置于最上层避免被内容控件遮挡）
        if (m_pBtnClose)
        {
            m_pBtnClose->move(width() - 36, 6);
            m_pBtnClose->raise();
        }
    }
}