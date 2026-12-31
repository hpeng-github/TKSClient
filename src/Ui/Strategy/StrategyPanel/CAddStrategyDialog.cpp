#include "CAddStrategyDialog.h"
#include <UiResource/CThemeDef.h>
#include <UiResource/CColorCenter.h>
#include <UiResource/CThemeManager.h>
#include <QtWidgets/qdialog.h>

namespace tkc
{
    CAddStrategyDialog::CAddStrategyDialog(const QStringList& groups, QWidget* parent)
        : tkb::IBaseDialog(QStringLiteral("新建策略"), QString(), parent)
        , m_pNameEdit(nullptr)
        , m_pGroupCombo(nullptr)
        , m_pDescEdit(nullptr)
        , m_pOkBtn(nullptr)
        , m_pCancelBtn(nullptr)
        , m_groups(groups)
    {
        setupUi();
        applyThemeStyle();
    }

    CAddStrategyDialog::~CAddStrategyDialog() {}

    void CAddStrategyDialog::setupUi()
    {
        setWindowTitle(QStringLiteral("新建策略"));
        setFixedSize(380, 240);
        setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

        QVBoxLayout* pMain = new QVBoxLayout(this);
        pMain->setContentsMargins(24, 24, 24, 20);
        pMain->setSpacing(14);

        // 标题
        tkb::CLabel* pTitle = new tkb::CLabel(QStringLiteral("新建策略"), this);
        QFont titleFont = pTitle->font();
        titleFont.setPointSize(14);
        titleFont.setBold(true);
        pTitle->setFont(titleFont);
        pMain->addWidget(pTitle);

        // 表单
        QGridLayout* pForm = new QGridLayout();
        pForm->setHorizontalSpacing(12);
        pForm->setVerticalSpacing(12);

        // 策略名称
        tkb::CLabel* pNameLabel = new tkb::CLabel(QStringLiteral("策略名称"), this);
        pNameLabel->setFixedWidth(60);
        m_pNameEdit = new tkb::CLineEdit(0, this);
        m_pNameEdit->setText(QStringLiteral("新策略"));
        m_pNameEdit->selectAll();
        pForm->addWidget(pNameLabel, 0, 0);
        pForm->addWidget(m_pNameEdit, 0, 1);

        // 分组
        tkb::CLabel* pGroupLabel = new tkb::CLabel(QStringLiteral("分组"), this);
        pGroupLabel->setFixedWidth(60);
        m_pGroupCombo = new tkb::CComboBox(0, this);
        m_pGroupCombo->setEditable(true);
        m_pGroupCombo->addItems(m_groups);
        if (m_groups.isEmpty())
            m_pGroupCombo->addItem(QStringLiteral("默认分组"));
        // 默认选中"默认分组"
        r_int32 defIdx = m_pGroupCombo->findText(QStringLiteral("默认分组"));
        if (defIdx >= 0) m_pGroupCombo->setCurrentIndex(defIdx);
        pForm->addWidget(pGroupLabel, 1, 0);
        pForm->addWidget(m_pGroupCombo, 1, 1);

        // 描述
        tkb::CLabel* pDescLabel = new tkb::CLabel(QStringLiteral("描述"), this);
        pDescLabel->setFixedWidth(60);
        m_pDescEdit = new tkb::CLineEdit(0, this);
        m_pDescEdit->setPlaceholderText(QStringLiteral("可选"));
        pForm->addWidget(pDescLabel, 2, 0);
        pForm->addWidget(m_pDescEdit, 2, 1);

        pMain->addLayout(pForm);

        // 弹性空间
        pMain->addStretch();

        // 按钮区
        QHBoxLayout* pBtnLayout = new QHBoxLayout();
        pBtnLayout->addStretch();

        m_pCancelBtn = new tkb::CPushButton(0, this);
        m_pCancelBtn->setText(QStringLiteral("取消"));
        m_pCancelBtn->setFixedSize(72, 30);
        m_pCancelBtn->setCursor(Qt::PointingHandCursor);
        pBtnLayout->addWidget(m_pCancelBtn);

        m_pOkBtn = new tkb::CPushButton(0, this);
        m_pOkBtn->setText(QStringLiteral("确定"));
        m_pOkBtn->setFixedSize(72, 30);
        m_pOkBtn->setCursor(Qt::PointingHandCursor);
        m_pOkBtn->setDefault(true);
        pBtnLayout->addWidget(m_pOkBtn);

        pMain->addLayout(pBtnLayout);

        // 连接
        connect(m_pOkBtn, &tkb::CPushButton::clicked, this, [this]() {
            if (!m_pNameEdit->text().trimmed().isEmpty())
                accept();
        });
        connect(m_pCancelBtn, &tkb::CPushButton::clicked, this, &QDialog::reject);
        connect(m_pNameEdit, &tkb::CLineEdit::returnPressed, this, [this]() {
            if (!m_pNameEdit->text().trimmed().isEmpty())
                accept();
        });
    }

    void CAddStrategyDialog::applyThemeStyle()
    {
        QColor bg       = TK_CLR(tkb::CLR_WIDGET_Normal);
        QColor textClr  = TK_CLR(tkb::CLR_TXT_Normal);
        QColor border   = TK_CLR(tkb::CLR_BasicBorder);
        QColor inputBg  = TK_CLR(tkb::CLR_BasicBase);
        QColor accent   = TK_CLR(tkb::CLR_Nav_Indicator);
        QColor hoverClr = TK_CLR(tkb::CLR_Button_Hover);

        // 柔和的 accent 变体
        QColor btnBase  = QColor::fromHslF(accent.hueF(), accent.saturationF() * 0.6, qMin(accent.lightnessF() + 0.06, 1.0));
        QColor btnHover = QColor::fromHslF(btnBase.hueF(), btnBase.saturationF(), qMin(btnBase.lightnessF() + 0.07, 1.0));
        QColor btnPress = QColor::fromHslF(btnBase.hueF(), btnBase.saturationF(), qMax(btnBase.lightnessF() - 0.05, 0.0));

        QString qss = QString(
            "QDialog { background: %1; }"
            "QLabel { color: %2; font-size: 13px; }"
            "QLineEdit, QComboBox {"
            "  background: %3;"
            "  color: %2;"
            "  border: 1px solid %4;"
            "  border-radius: 3px;"
            "  padding: 5px 8px;"
            "  font-size: 13px;"
            "}"
            "QLineEdit:focus, QComboBox:focus { border: 1px solid %5; }"
            "QComboBox::drop-down { border: none; width: 20px; }"
            "QComboBox QAbstractItemView {"
            "  background: %3;"
            "  color: %2;"
            "  border: 1px solid %4;"
            "  selection-background-color: %5;"
            "}"
            "QPushButton {"
            "  border-radius: 3px;"
            "  font-size: 13px;"
            "}"
            "QPushButton#cancelBtn {"
            "  background: %3;"
            "  color: %2;"
            "  border: 1px solid %4;"
            "}"
            "QPushButton#cancelBtn:hover { background: %6; }"
            "QPushButton#okBtn {"
            "  background: %7;"
            "  color: white;"
            "  border: none;"
            "}"
            "QPushButton#okBtn:hover { background: %8; }"
            "QPushButton#okBtn:pressed { background: %9; }"
        ).arg(bg.name(), textClr.name(), inputBg.name(), border.name(),
              accent.name(), hoverClr.name(),
              btnBase.name(), btnHover.name(), btnPress.name());

        setStyleSheet(qss);
        m_pOkBtn->setObjectName("okBtn");
        m_pCancelBtn->setObjectName("cancelBtn");
    }

    QString CAddStrategyDialog::strategyName() const
    {
        return m_pNameEdit ? m_pNameEdit->text().trimmed() : QString();
    }

    QString CAddStrategyDialog::strategyGroup() const
    {
        if (!m_pGroupCombo) return QStringLiteral("默认分组");
        QString g = m_pGroupCombo->currentText().trimmed();
        return g.isEmpty() ? QStringLiteral("默认分组") : g;
    }

    QString CAddStrategyDialog::strategyDescription() const
    {
        return m_pDescEdit ? m_pDescEdit->text().trimmed() : QString();
    }
}
