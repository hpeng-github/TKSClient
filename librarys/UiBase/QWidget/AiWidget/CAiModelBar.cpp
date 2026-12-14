#include "CAiModelBar.h"
#include <QWidget/BaseWidget/CPushButton.h>
#include <QWidget/BaseWidget/CLabel.h>
#include <UiResource/CThemeManager.h>
#include <QtWidgets/qframe.h>
#include <QtWidgets/qlayout.h>
#include <QtWidgets/qcheckbox.h>
#include <QtGui/qevent.h>
#include <QtGui/qpainter.h>
#include <QtGui/qpen.h>
#include <QtGui/qbrush.h>
#include <QtGui/qfontmetrics.h>
#include <functional>

namespace tkb
{
    static constexpr r_int32 ID_SETTINGS_BTN = 9002;
    static constexpr r_int32 ID_CLEAR_BTN    = 9003;
    static constexpr r_int32 ID_CLOSE_BTN    = 9004;

    // ── 模型选择按钮（自绘下拉箭头）──────────────────────────────────
    class CModelBtn : public QWidget
    {
    public:
        CModelBtn(QWidget* pParent)
            : QWidget(pParent)
            , m_qsText(QStringLiteral("Auto"))
        {
            setObjectName("ai_model_btn");
            setCursor(Qt::PointingHandCursor);
            setMinimumHeight(32);
        }

        void setText(const QString& qsText) { m_qsText = qsText; update(); }

        std::function<void()> m_fnClicked;

    protected:
        void mousePressEvent(QMouseEvent*) override
        {
            if (m_fnClicked) m_fnClicked();
        }

        void paintEvent(QPaintEvent*) override
        {
            QPainter p(this);
            p.setRenderHint(QPainter::Antialiasing, true);

            const int nW = width();
            const int nH = height();

            // 背景
            bool bHover = underMouse();
            QColor clrBg = bHover ? TK_CLR(CLR_BasicHover) : TK_CLR(CLR_BasicBase);
            QColor clrBorder = bHover ? TK_CLR(CLR_PrimaryNormal) : TK_CLR(CLR_BasicBorder);
            QColor clrText = TK_CLR(CLR_TXT_Normal);
            QColor clrArrow = TK_CLR(CLR_TXT_DetailsNormal);

            p.setPen(Qt::NoPen);
            p.setBrush(QBrush(clrBg));
            p.drawRoundedRect(1, 1, nW - 2, nH - 2, 6, 6);

            p.setPen(QPen(clrBorder, 1));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(1, 1, nW - 2, nH - 2, 6, 6);

            // 模型名
            p.setPen(QPen(clrText));
            QFont fontText = this->font();
            fontText.setPointSize(9);
            p.setFont(fontText);
            QRect rectText(12, 0, nW - 30, nH);
            p.drawText(rectText, Qt::AlignLeft | Qt::AlignVCenter, m_qsText);

            // 下拉箭头 — chevron-down（和 CComboBox 一致的 v 形线条）
            int nArrowX = nW - 18;
            int nArrowY = nH / 2;
            int nArrowSize = 4;
            p.setRenderHint(QPainter::Antialiasing, true);
            QPen penArrow(clrArrow);
            penArrow.setWidth(2);
            penArrow.setCapStyle(Qt::RoundCap);
            p.setPen(penArrow);
            p.setBrush(Qt::NoBrush);
            p.drawLine(nArrowX - nArrowSize, nArrowY - nArrowSize / 2,
                       nArrowX, nArrowY + nArrowSize / 2);
            p.drawLine(nArrowX, nArrowY + nArrowSize / 2,
                       nArrowX + nArrowSize, nArrowY - nArrowSize / 2);
        }

    private:
        QString m_qsText;
    };

    // ── iOS 风格滑动开关 ───────────────────────────────────────────────
    class CToggleSwitch : public QWidget
    {
    public:
        CToggleSwitch(bool bChecked, QWidget* pParent)
            : QWidget(pParent)
            , m_bChecked(bChecked)
        {
            setFixedSize(38, 20);
            setCursor(Qt::PointingHandCursor);
            setAttribute(Qt::WA_StyledBackground, false);
        }

        bool isChecked() const { return m_bChecked; }

        std::function<void(bool)> m_fnToggled;

    protected:
        void mousePressEvent(QMouseEvent* pEvent) override
        {
            if (pEvent->button() == Qt::LeftButton)
            {
                m_bChecked = !m_bChecked;
                update();
                if (m_fnToggled) m_fnToggled(m_bChecked);
            }
            QWidget::mousePressEvent(pEvent);
        }

        void paintEvent(QPaintEvent*) override
        {
            QPainter p(this);
            p.setRenderHint(QPainter::Antialiasing, true);

            const int nW = width();
            const int nH = height();
            const int nRadius = nH / 2;

            // 轨道背景
            QColor clrTrack = m_bChecked
                ? TK_CLR(CLR_PrimaryNormal)
                : TK_CLR(CLR_BasicBaseDeep);

            p.setPen(Qt::NoPen);
            p.setBrush(QBrush(clrTrack));
            p.drawRoundedRect(0, 0, nW, nH, nRadius, nRadius);

            // 滑块圆圈
            const int nCircleSize = nH - 4;
            const int nCircleY = 2;
            int nCircleX = m_bChecked ? (nW - nCircleSize - 2) : 2;

            QColor clrCircle = TK_CLR(CLR_TXT_InvertNormal);
            p.setBrush(QBrush(clrCircle));
            p.drawEllipse(nCircleX, nCircleY, nCircleSize, nCircleSize);
        }

    private:
        bool m_bChecked;
    };

    // ── 模型选择弹出面板 ──────────────────────────────────────────────
    class CAiModelPopup : public QFrame
    {
    public:
        CAiModelPopup(r_int32 nCurrentModel, bool bAuto, QWidget* pParent)
            : QFrame(pParent, Qt::Popup)
            , m_nSelectedModel(nCurrentModel)
            , m_bAuto(bAuto)
        {
            setObjectName("ai_model_popup");
            setFrameShape(QFrame::NoFrame);
            setAttribute(Qt::WA_StyledBackground);

            // 根据最长模型名计算弹出框宽度
            QFontMetrics fm(font());
            int nMaxNameW = 0;
            for (r_int32 i = AI_MODEL_GPT_4O; i <= AI_MODEL_CUSTOM; ++i)
                nMaxNameW = qMax(nMaxNameW, fm.horizontalAdvance(aiModelDisplayName(i)));
            // 内容宽度 = 名字宽 + 勾选标记20 + 行内边距24 + 外边距8
            int nMinW = qMax(280, nMaxNameW + 52);
            setMinimumWidth(nMinW);
            setFixedWidth(nMinW);

            QVBoxLayout* pLayout = new QVBoxLayout(this);
            pLayout->setContentsMargins(4, 4, 4, 4);
            pLayout->setSpacing(0);

            // ── Auto 行 ──
            QWidget* pAutoRow = new QWidget(this);
            pAutoRow->setObjectName("ai_auto_row");
            QHBoxLayout* pAutoLayout = new QHBoxLayout(pAutoRow);
            pAutoLayout->setContentsMargins(12, 10, 12, 10);
            pAutoLayout->setSpacing(8);

            QVBoxLayout* pAutoText = new QVBoxLayout();
            pAutoText->setSpacing(2);

            CLabel* pAutoLabel = new CLabel(QStringLiteral("Auto"), pAutoRow);
            pAutoLabel->setObjectName("ai_auto_label");

            CLabel* pAutoDesc = new CLabel(QStringLiteral("自动选择最佳可用模型"), pAutoRow);
            pAutoDesc->setObjectName("ai_auto_desc");

            pAutoText->addWidget(pAutoLabel);
            pAutoText->addWidget(pAutoDesc);

            m_pToggle = new CToggleSwitch(bAuto, pAutoRow);

            pAutoLayout->addLayout(pAutoText);
            pAutoLayout->addStretch();
            pAutoLayout->addWidget(m_pToggle);

            pLayout->addWidget(pAutoRow);

            // 分隔线
            QFrame* pDivider1 = new QFrame(this);
            pDivider1->setFixedHeight(1);
            pDivider1->setObjectName("ai_divider");
            pLayout->addWidget(pDivider1);

            // ── 模型列表 ──
            for (r_int32 i = AI_MODEL_GPT_4O; i <= AI_MODEL_CUSTOM; ++i)
            {
                QWidget* pRow = new QWidget(this);
                pRow->setObjectName("ai_model_row");
                QHBoxLayout* pRowLayout = new QHBoxLayout(pRow);
                pRowLayout->setContentsMargins(12, 8, 12, 8);
                pRowLayout->setSpacing(6);

                CLabel* pName = new CLabel(aiModelDisplayName(i), pRow);
                pName->setObjectName("ai_model_name");

                // 勾选标记
                CLabel* pCheck = new CLabel(QStringLiteral("✓"), pRow);
                pCheck->setObjectName("ai_model_check");
                pCheck->setFixedSize(20, 20);
                pCheck->setAlignment(Qt::AlignCenter);

                pRowLayout->addWidget(pName);
                pRowLayout->addStretch();
                pRowLayout->addWidget(pCheck);

                pRow->installEventFilter(this);
                pRow->setProperty("model_id", i);
                pLayout->addWidget(pRow);
                m_modelRows.append(pRow);
                m_checkLabels.append(pCheck);
            }

            // 分隔线
            QFrame* pDivider2 = new QFrame(this);
            pDivider2->setFixedHeight(1);
            pDivider2->setObjectName("ai_divider");
            pLayout->addWidget(pDivider2);

            // ── 添加模型按钮 ──
            QWidget* pAddRow = new QWidget(this);
            pAddRow->setObjectName("ai_add_row");
            QHBoxLayout* pAddLayout = new QHBoxLayout(pAddRow);
            pAddLayout->setContentsMargins(12, 8, 12, 8);
            pAddLayout->setSpacing(6);

            CLabel* pAddIcon = new CLabel(QStringLiteral("+"), pAddRow);
            pAddIcon->setObjectName("ai_add_icon");
            pAddIcon->setFixedSize(20, 20);
            pAddIcon->setAlignment(Qt::AlignCenter);

            CLabel* pAddText = new CLabel(QStringLiteral("添加模型"), pAddRow);
            pAddText->setObjectName("ai_add_text");

            pAddLayout->addWidget(pAddIcon);
            pAddLayout->addWidget(pAddText);
            pAddLayout->addStretch();

            pAddRow->installEventFilter(this);
            pAddRow->setCursor(Qt::PointingHandCursor);
            pLayout->addWidget(pAddRow);

            applyPopupStyle();
            updateRowStates();

            // 开关切换
            m_pToggle->m_fnToggled = [this](bool bChecked) {
                m_bAuto = bChecked;
                updateRowStates();
                if (m_fnAutoToggled) m_fnAutoToggled(bChecked);
            };
        }

        std::function<void(r_int32)> m_fnModelSelected;
        std::function<void(bool)>    m_fnAutoToggled;
        std::function<void()>        m_fnAddModel;

    protected:
        bool eventFilter(QObject* pObj, QEvent* pEvent) override
        {
            QWidget* pRow = qobject_cast<QWidget*>(pObj);
            if (!pRow)
                return QFrame::eventFilter(pObj, pEvent);

            if (pEvent->type() == QEvent::MouseButtonPress)
            {
                if (pRow->objectName() == "ai_add_row")
                {
                    if (m_fnAddModel) m_fnAddModel();
                    close();
                    return true;
                }

                if (!m_bAuto)
                {
                    r_int32 nModel = pRow->property("model_id").toInt();
                    m_nSelectedModel = nModel;
                    updateCheckMarks();
                    if (m_fnModelSelected) m_fnModelSelected(nModel);
                    close();
                    return true;
                }
            }
            else if (pEvent->type() == QEvent::Enter)
            {
                if (pRow->objectName() == "ai_add_row" || !m_bAuto)
                    pRow->setProperty("hovered", true);
                    applyRowHover(pRow, true);
            }
            else if (pEvent->type() == QEvent::Leave)
            {
                applyRowHover(pRow, false);
            }
            return QFrame::eventFilter(pObj, pEvent);
        }

    private:
        void applyPopupStyle()
        {
            setStyleSheet(QString(
                "QFrame#ai_model_popup {"
                "  background-color: %1;"
                "  border: 1px solid %2;"
                "  border-radius: 8px;"
                "}"
                "QFrame#ai_divider {"
                "  background-color: %3;"
                "  border: none;"
                "}"
                "QLabel#ai_auto_label {"
                "  font-size: 13px; font-weight: 600;"
                "  color: %4; background: transparent; border: none;"
                "}"
                "QLabel#ai_auto_desc {"
                "  font-size: 11px;"
                "  color: %5; background: transparent; border: none;"
                "}"
                "QLabel#ai_model_name {"
                "  font-size: 13px;"
                "  color: %4; background: transparent; border: none;"
                "}"
                "QLabel#ai_model_check {"
                "  font-size: 13px; font-weight: bold;"
                "  color: %6; background: transparent; border: none;"
                "}"
                "QLabel#ai_add_icon {"
                "  font-size: 16px; font-weight: bold;"
                "  color: %6; background: transparent; border: none;"
                "}"
                "QLabel#ai_add_text {"
                "  font-size: 13px;"
                "  color: %5; background: transparent; border: none;"
                "}"
            ).arg(
                TK_CLR(CLR_PopupBase).name(),          // %1 popup bg
                TK_CLR(CLR_PopupBorder).name(),         // %2 border
                TK_CLR(CLR_LINE_SPILTTER).name(),       // %3 divider
                TK_CLR(CLR_TXT_Normal).name(),          // %4 normal text
                TK_CLR(CLR_TXT_DetailsNormal).name(),   // %5 details text
                TK_CLR(CLR_PrimaryNormal).name()        // %6 accent color
            ));
        }

        void applyRowHover(QWidget* pRow, bool bHover)
        {
            if (bHover)
            {
                bool bCanHover = (pRow->objectName() == "ai_add_row") || !m_bAuto;
                if (bCanHover)
                {
                    pRow->setStyleSheet(
                        QString("QWidget#ai_model_row, QWidget#ai_add_row {"
                                "  background-color: %1; border-radius: 6px;"
                                "}")
                            .arg(TK_CLR(CLR_BasicHover).name()));
                }
            }
            else
            {
                pRow->setStyleSheet(
                    "QWidget#ai_model_row, QWidget#ai_add_row {"
                    "  background: transparent; border: none;"
                    "}");
            }
        }

        void updateRowStates()
        {
            QColor clrNormal = TK_CLR(CLR_TXT_Normal);
            QColor clrDisabled = TK_CLR(CLR_TXT_DisableNormal);
            QString qsColor = m_bAuto ? clrDisabled.name() : clrNormal.name();

            for (QWidget* pRow : m_modelRows)
            {
                pRow->setEnabled(!m_bAuto);
                CLabel* pName = pRow->findChild<CLabel*>("ai_model_name");
                CLabel* pCheck = pRow->findChild<CLabel*>("ai_model_check");
                if (pName)
                    pName->setStyleSheet(
                        QString("font-size: 13px; color: %1; background: transparent; border: none;")
                            .arg(qsColor));
                // Auto 开启时隐藏所有勾选标记
                if (pCheck)
                    pCheck->setVisible(!m_bAuto);
            }
            updateCheckMarks();
        }

        void updateCheckMarks()
        {
            for (int i = 0; i < m_checkLabels.size(); ++i)
            {
                CLabel* pCheck = m_checkLabels[i];
                if (!pCheck) continue;
                bool bShouldShow = !m_bAuto && (AI_MODEL_GPT_4O + i == m_nSelectedModel);
                pCheck->setVisible(bShouldShow);
            }
        }

        r_int32          m_nSelectedModel;
        bool             m_bAuto;
        CToggleSwitch*   m_pToggle;
        QList<QWidget*>  m_modelRows;
        QList<CLabel*>   m_checkLabels;
    };

    // ── ModelBar private ───────────────────────────────────────────────
    class CAiModelBarPrivate
    {
    public:
        CAiModelBarPrivate(CAiModelBar* _this)
            : impl(_this)
            , m_pTitleLabel(nullptr)
            , m_pModelBtn(nullptr)
            , m_pSettingsBtn(nullptr)
            , m_pClearBtn(nullptr)
            , m_pCloseBtn(nullptr)
            , m_nCurrentModel(AI_MODEL_GPT_4O)
            , m_bAutoMode(true)
        {}

        CAiModelBar*     impl;
        CLabel*          m_pTitleLabel;
        CModelBtn*       m_pModelBtn;
        CPushButton*     m_pSettingsBtn;
        CPushButton*     m_pClearBtn;
        CPushButton*     m_pCloseBtn;
        r_int32          m_nCurrentModel;
        bool             m_bAutoMode;
    };

    CAiModelBar::CAiModelBar(QWidget* pParent)
        : CWidget("ai_model_bar", pParent)
    {
        impl = boost::make_shared<CAiModelBarPrivate>(this);

        setObjectName("ai_model_bar");
        setFixedHeight(52);

        QHBoxLayout* pLayout = new QHBoxLayout(this);
        pLayout->setContentsMargins(12, 6, 12, 6);
        pLayout->setSpacing(10);

        impl->m_pTitleLabel = new CLabel(QStringLiteral("AI 助手"), this);
        impl->m_pTitleLabel->setObjectName("ai_title_label");

        // 模型选择按钮（自绘下拉箭头）
        impl->m_pModelBtn = new CModelBtn(this);
        impl->m_pModelBtn->setText(QStringLiteral("Auto"));
        impl->m_pModelBtn->setMinimumWidth(130);

        impl->m_pSettingsBtn = new CPushButton(ID_SETTINGS_BTN, this);
        impl->m_pSettingsBtn->setObjectName("ai_settings_btn");
        impl->m_pSettingsBtn->setText(QStringLiteral("设置"));
        impl->m_pSettingsBtn->setCursor(Qt::PointingHandCursor);

        impl->m_pClearBtn = new CPushButton(ID_CLEAR_BTN, this);
        impl->m_pClearBtn->setObjectName("ai_clear_btn");
        impl->m_pClearBtn->setText(QStringLiteral("清空"));
        impl->m_pClearBtn->setCursor(Qt::PointingHandCursor);

        impl->m_pCloseBtn = new CPushButton(ID_CLOSE_BTN, this);
        impl->m_pCloseBtn->setObjectName("ai_close_btn");
        impl->m_pCloseBtn->setText(QStringLiteral("✕"));
        impl->m_pCloseBtn->setCursor(Qt::PointingHandCursor);
        impl->m_pCloseBtn->setFixedSize(28, 28);

        pLayout->addWidget(impl->m_pTitleLabel);
        pLayout->addStretch();
        pLayout->addWidget(impl->m_pModelBtn);
        pLayout->addWidget(impl->m_pSettingsBtn);
        pLayout->addWidget(impl->m_pClearBtn);
        pLayout->addWidget(impl->m_pCloseBtn);

        setStyleSheet(buildStyleSheet());

        // 模型按钮点击 → 弹出选择面板
        impl->m_pModelBtn->m_fnClicked = [this]() {
            showModelPopup();
        };

        connect(impl->m_pSettingsBtn, &QAbstractButton::clicked, this, [this]() {
            emit settingsClicked();
        });

        connect(impl->m_pClearBtn, &QAbstractButton::clicked, this, [this]() {
            emit clearChatClicked();
        });

        connect(impl->m_pCloseBtn, &QAbstractButton::clicked, this, [this]() {
            emit closeRequested();
        });
    }

    CAiModelBar::~CAiModelBar()
    {
    }

    void CAiModelBar::showModelPopup()
    {
        if (!impl)
            return;

        CAiModelPopup* pPopup = new CAiModelPopup(impl->m_nCurrentModel, impl->m_bAutoMode, this);

        pPopup->m_fnModelSelected = [this](r_int32 nModel) {
            impl->m_nCurrentModel = nModel;
            impl->m_pModelBtn->setText(aiModelDisplayName(nModel));
            emit modelChanged(nModel);
        };

        pPopup->m_fnAutoToggled = [this, pPopup](bool bAuto) {
            impl->m_bAutoMode = bAuto;
            if (bAuto)
            {
                impl->m_pModelBtn->setText(QStringLiteral("Auto"));
                emit modelChanged(AI_MODEL_AUTO);
                pPopup->close();
            }
            else
            {
                impl->m_pModelBtn->setText(aiModelDisplayName(impl->m_nCurrentModel));
                emit modelChanged(impl->m_nCurrentModel);
            }
            emit autoModeChanged(bAuto);
        };

        pPopup->m_fnAddModel = [this]() {
            emit settingsClicked();
        };

        // 定位到模型按钮下方
        pPopup->adjustSize();
        QPoint ptPos = impl->m_pModelBtn->mapToGlobal(QPoint(0, impl->m_pModelBtn->height()));
        pPopup->move(ptPos.x(), ptPos.y() + 4);
        pPopup->show();
    }

    r_int32 CAiModelBar::currentModel() const
    {
        if (!impl)
            return AI_MODEL_AUTO;
        return impl->m_bAutoMode ? AI_MODEL_AUTO : impl->m_nCurrentModel;
    }

    bool CAiModelBar::isAutoMode() const
    {
        if (!impl) return true;
        return impl->m_bAutoMode;
    }

    void CAiModelBar::setCurrentModel(r_int32 nModel)
    {
        if (!impl)
            return;
        if (nModel == AI_MODEL_AUTO)
        {
            impl->m_bAutoMode = true;
            impl->m_pModelBtn->setText(QStringLiteral("Auto"));
        }
        else
        {
            impl->m_bAutoMode = false;
            impl->m_nCurrentModel = nModel;
            impl->m_pModelBtn->setText(aiModelDisplayName(nModel));
        }
    }

    QString CAiModelBar::buildStyleSheet()
    {
        return QString(
            "QWidget#ai_model_bar {"
            "  background-color: %1;"
            "  border-bottom: 1px solid %2;"
            "}"
            "QLabel#ai_title_label {"
            "  color: %3;"
            "  font-size: 14px;"
            "  font-weight: bold;"
            "}"
            "QPushButton#ai_settings_btn, QPushButton#ai_clear_btn {"
            "  background-color: transparent;"
            "  border: none;"
            "  border-radius: 6px;"
            "  color: %8;"
            "  font-size: 12px;"
            "  padding: 5px 12px;"
            "}"
            "QPushButton#ai_settings_btn:hover, QPushButton#ai_clear_btn:hover {"
            "  background-color: %7;"
            "  color: %3;"
            "}"
            "QPushButton#ai_settings_btn:pressed, QPushButton#ai_clear_btn:pressed {"
            "  background-color: %6;"
            "  color: #FFFFFF;"
            "}"
            "QPushButton#ai_close_btn {"
            "  background-color: transparent;"
            "  border: none;"
            "  border-radius: 6px;"
            "  color: %8;"
            "  font-size: 13px;"
            "}"
            "QPushButton#ai_close_btn:hover {"
            "  background-color: %7;"
            "  color: %3;"
            "}"
        ).arg(
            TK_CLR(CLR_Toolbar_Base).name(),         // %1 - frame background
            TK_CLR(CLR_LINE_SPILTTER).name(),        // %2 - frame bottom border
            TK_CLR(CLR_TXT_Normal).name(),           // %3 - title text color
            TK_CLR(CLR_BasicBase).name(),            // %4 - model btn bg
            TK_CLR(CLR_BasicBorder).name(),          // %5 - model btn border
            TK_CLR(CLR_PrimaryNormal).name(),        // %6 - primary accent
            TK_CLR(CLR_BasicHover).name(),           // %7 - hover bg
            TK_CLR(CLR_TXT_DetailsNormal).name()     // %8 - btn text
        );
    }

    void CAiModelBar::themeChanged(tkb::EThemeMode omd, tkb::EThemeMode nmd)
    {
        setStyleSheet(buildStyleSheet());
    }

    void CAiModelBar::paintEvent(QPaintEvent* pEvent)
    {
        CWidget::paintEvent(pEvent);
    }
}
