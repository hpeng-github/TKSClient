#include "CAiModelBar.h"
#include <QWidget/BaseWidget/CPushButton.h>
#include <QWidget/BaseWidget/CLabel.h>
#include <QWidget/BaseWidget/CFrame.h>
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
    // 常用 SVG 路径
    static const QString SVG_SELECT = QStringLiteral(":/iconfont/image/svg/Common/tk_img_common_select.svg");
    static const QString SVG_CLOSE  = QStringLiteral(":/iconfont/image/svg/Common/tk_img_common_close.svg");
    static const QString SVG_ADD    = QStringLiteral(":/iconfont/image/svg/Common/tk_img_common_add.svg");
    static const QString SVG_EDIT   = QStringLiteral(":/iconfont/image/svg/Common/tk_img_common_edit.svg");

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
            , m_bHover(false)
        {
            setObjectName("ai_model_btn");
            setCursor(Qt::PointingHandCursor);
            setMinimumHeight(30);
            setAttribute(Qt::WA_StyledBackground, false);
        }

        void setText(const QString& qsText) { m_qsText = qsText; update(); }

        std::function<void()> m_fnClicked;

    protected:
        void enterEvent(QEnterEvent*) override { m_bHover = true; update(); }
        void leaveEvent(QEvent*) override { m_bHover = false; update(); }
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

            QColor clrBg = m_bHover ? TK_CLR(CLR_BasicHover) : TK_CLR(CLR_BasicBase);
            QColor clrBorder = m_bHover ? TK_CLR(CLR_PrimaryNormal) : TK_CLR(CLR_BasicBorder);
            QColor clrText = TK_CLR(CLR_TXT_Normal);
            QColor clrArrow = TK_CLR(CLR_TXT_DetailsNormal);

            p.setPen(Qt::NoPen);
            p.setBrush(QBrush(clrBg));
            p.drawRoundedRect(1, 1, nW - 2, nH - 2, 6, 6);

            p.setPen(QPen(clrBorder, 1));
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(1, 1, nW - 2, nH - 2, 6, 6);

            p.setPen(QPen(clrText));
            QFont fontText = this->font();
            fontText.setPixelSize(12);
            p.setFont(fontText);
            QRect rectText(14, 0, nW - 32, nH);
            p.drawText(rectText, Qt::AlignLeft | Qt::AlignVCenter, m_qsText);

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
        bool    m_bHover;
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
        CAiModelPopup(r_int32 nCurrentModel, bool bAuto, const QString& qsCustomName, QWidget* pParent)
            : QFrame(pParent, Qt::Popup)
            , m_nSelectedModel(nCurrentModel)
            , m_bAuto(bAuto)
            , m_qsCustomName(qsCustomName)
            , m_bHasCustomModel(!qsCustomName.isEmpty())
            , m_pToggle(nullptr)
            , m_pDeleteLabel(nullptr)
        {
            setObjectName("ai_model_popup");
            setFrameShape(QFrame::NoFrame);
            setAttribute(Qt::WA_StyledBackground);

            // 弹出框宽度：取最长模型名 + 充足留白，最小 320px
            QFontMetrics fm(font());
            int nMaxNameW = 0;
            for (r_int32 i = AI_MODEL_GPT_4O; i <= AI_MODEL_CUSTOM; ++i)
                nMaxNameW = qMax(nMaxNameW, fm.horizontalAdvance(aiModelDisplayName(i)));
            int nMinW = qMax(360, nMaxNameW + 100);
            setMinimumWidth(nMinW);
            setFixedWidth(nMinW);

            QVBoxLayout* pLayout = new QVBoxLayout(this);
            pLayout->setContentsMargins(6, 6, 6, 6);
            pLayout->setSpacing(2);

            // ── Auto 行 ──
            QWidget* pAutoRow = new QWidget(this);
            pAutoRow->setObjectName("ai_auto_row");
            QHBoxLayout* pAutoLayout = new QHBoxLayout(pAutoRow);
            pAutoLayout->setContentsMargins(14, 8, 14, 8);
            pAutoLayout->setSpacing(8);

            QVBoxLayout* pAutoText = new QVBoxLayout();
            pAutoText->setSpacing(0);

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
            CFrame* pDivider1 = new CFrame(this);
            pDivider1->setFixedHeight(1);
            pDivider1->setObjectName("ai_divider");
            pLayout->addWidget(pDivider1);

            pLayout->addSpacing(2);

            // ── 分组标题：内置模型 ──
            {
                QWidget* pGroupWrap = new QWidget(this);
                pGroupWrap->setObjectName("ai_group_wrap");
                QHBoxLayout* pGroupLayout = new QHBoxLayout(pGroupWrap);
                pGroupLayout->setContentsMargins(14, 8, 14, 4);
                pGroupLayout->setSpacing(8);
                CLabel* pLabel = new CLabel(QStringLiteral("内置模型"), pGroupWrap);
                pLabel->setObjectName("ai_group_label");
                pLabel->setStyleSheet(QStringLiteral(
                    "font-size: 11px; font-weight: 600; color: %1; background: transparent; border: none;")
                    .arg(TK_CLR(CLR_TXT_DisableNormal).name()));
                pGroupLayout->addWidget(pLabel);
                // 分组标题右侧细线
                CFrame* pLine = new CFrame(pGroupWrap);
                pLine->setObjectName("ai_group_line");
                pLine->setFixedHeight(1);
                pLine->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
                pGroupLayout->addWidget(pLine, 1);
                pLayout->addWidget(pGroupWrap);
            }

            // ── 内置模型列表 (GPT_4O ~ SILICONFLOW_GLM) ──
            for (r_int32 i = AI_MODEL_GPT_4O; i <= AI_MODEL_SILICONFLOW_GLM; ++i)
            {
                QWidget* pRow = new QWidget(this);
                pRow->setObjectName("ai_model_row");
                QHBoxLayout* pRowLayout = new QHBoxLayout(pRow);
                pRowLayout->setContentsMargins(14, 5, 14, 5);
                pRowLayout->setSpacing(8);

                CLabel* pName = new CLabel(aiModelDisplayName(i), pRow);
                pName->setObjectName("ai_model_name");

                CLabel* pCheck = new CLabel(pRow);
                pCheck->setObjectName("ai_model_check");
                pCheck->setFixedSize(18, 20);
                pCheck->setAlignment(Qt::AlignCenter);
                { const QPixmap* pix = TK_SVG_PIXMAP(SVG_SELECT, CLR_basics_Green);
                  if (pix && !pix->isNull()) pCheck->setPixmap(pix->scaled(14, 14, Qt::KeepAspectRatio, Qt::SmoothTransformation)); }

                pRowLayout->addWidget(pCheck);
                pRowLayout->addWidget(pName);
                pRowLayout->addStretch();

                pRow->installEventFilter(this);
                pRow->setProperty("model_id", i);
                pLayout->addWidget(pRow);
                m_modelRows.append(pRow);
                m_checkLabels.append(pCheck);
            }

            // 分隔线
            CFrame* pDivider2 = new CFrame(this);
            pDivider2->setFixedHeight(1);
            pDivider2->setObjectName("ai_divider");
            pLayout->addWidget(pDivider2);

            pLayout->addSpacing(2);

            // ── 分组标题：自定义 ──
            QWidget* pGroupWrap2 = new QWidget(this);
            pGroupWrap2->setObjectName("ai_group_wrap");
            pGroupWrap2->setVisible(m_bHasCustomModel);
            {
                QHBoxLayout* pGroupLayout = new QHBoxLayout(pGroupWrap2);
                pGroupLayout->setContentsMargins(14, 8, 14, 4);
                pGroupLayout->setSpacing(8);
                CLabel* pLabel = new CLabel(QStringLiteral("自定义"), pGroupWrap2);
                pLabel->setObjectName("ai_group_label");
                pLabel->setStyleSheet(QStringLiteral(
                    "font-size: 11px; font-weight: 600; color: %1; background: transparent; border: none;")
                    .arg(TK_CLR(CLR_TXT_DisableNormal).name()));
                pGroupLayout->addWidget(pLabel);
                CFrame* pLine2 = new CFrame(pGroupWrap2);
                pLine2->setObjectName("ai_group_line");
                pLine2->setFixedHeight(1);
                pLine2->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
                pGroupLayout->addWidget(pLine2, 1);
            }
            pLayout->addWidget(pGroupWrap2);

            // ── 自定义模型 ──
            if (m_bHasCustomModel)
            {
                r_int32 i = AI_MODEL_CUSTOM;
                QWidget* pRow = new QWidget(this);
                pRow->setObjectName("ai_model_row");
                QHBoxLayout* pRowLayout = new QHBoxLayout(pRow);
                pRowLayout->setContentsMargins(14, 5, 14, 5);
                pRowLayout->setSpacing(8);

                CLabel* pName = new CLabel(m_qsCustomName.isEmpty()
                    ? aiModelDisplayName(i) : m_qsCustomName, pRow);
                pName->setObjectName("ai_model_name");

                CLabel* pCheck = new CLabel(pRow);
                pCheck->setObjectName("ai_model_check");
                pCheck->setFixedSize(18, 20);
                pCheck->setAlignment(Qt::AlignCenter);
                { const QPixmap* pix = TK_SVG_PIXMAP(SVG_SELECT, CLR_basics_Green);
                  if (pix && !pix->isNull()) pCheck->setPixmap(pix->scaled(14, 14, Qt::KeepAspectRatio, Qt::SmoothTransformation)); }

                // 编辑按钮 (SVG 图标)
                CLabel* pEdit = new CLabel(pRow);
                pEdit->setObjectName("ai_edit_btn");
                pEdit->setFixedSize(16, 16);
                pEdit->setAlignment(Qt::AlignCenter);
                pEdit->setCursor(Qt::PointingHandCursor);
                { const QPixmap* pix = TK_SVG_PIXMAP(SVG_EDIT, CLR_TXT_DisableNormal);
                  if (pix && !pix->isNull()) pEdit->setPixmap(pix->scaled(14, 14, Qt::KeepAspectRatio, Qt::SmoothTransformation)); }
                pEdit->installEventFilter(this);
                pEdit->setProperty("edit_custom", true);

                // 删除按钮 (SVG 图标)
                CLabel* pDelete = new CLabel(pRow);
                pDelete->setObjectName("ai_delete_btn");
                pDelete->setFixedSize(16, 16);
                pDelete->setAlignment(Qt::AlignCenter);
                pDelete->setCursor(Qt::PointingHandCursor);
                { const QPixmap* pix = TK_SVG_PIXMAP(SVG_CLOSE, CLR_TXT_DisableNormal);
                  if (pix && !pix->isNull()) pDelete->setPixmap(pix->scaled(14, 14, Qt::KeepAspectRatio, Qt::SmoothTransformation)); }
                pDelete->installEventFilter(this);
                pDelete->setProperty("delete_custom", true);

                pRowLayout->addWidget(pCheck);
                pRowLayout->addWidget(pName);
                pRowLayout->addStretch();
                pRowLayout->addWidget(pEdit);
                pRowLayout->addWidget(pDelete);

                pRow->installEventFilter(this);
                pRow->setProperty("model_id", i);
                pLayout->addWidget(pRow);
                m_modelRows.append(pRow);
                m_checkLabels.append(pCheck);
                m_pDeleteLabel = pDelete;
            }

            // 间距 + 分隔线
            pLayout->addSpacing(4);
            CFrame* pDividerAdd = new CFrame(this);
            pDividerAdd->setFixedHeight(1);
            pDividerAdd->setObjectName("ai_divider");
            pLayout->addWidget(pDividerAdd);

            // ── 添加模型按钮 ──
            QWidget* pAddRow = new QWidget(this);
            pAddRow->setObjectName("ai_add_row");
            QHBoxLayout* pAddLayout = new QHBoxLayout(pAddRow);
            pAddLayout->setContentsMargins(14, 6, 14, 6);
            pAddLayout->setSpacing(8);

            CLabel* pAddIcon = new CLabel(pAddRow);
            pAddIcon->setObjectName("ai_add_icon");
            pAddIcon->setFixedSize(16, 16);
            pAddIcon->setAlignment(Qt::AlignCenter);
            { const QPixmap* pix = TK_SVG_PIXMAP(SVG_ADD, CLR_PrimaryNormal);
              if (pix && !pix->isNull()) pAddIcon->setPixmap(pix->scaled(14, 14, Qt::KeepAspectRatio, Qt::SmoothTransformation)); }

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

            // 清除所有子控件的 tooltip（CLabel 构造函数会自动设置）
            for (QWidget* pChild : findChildren<QWidget*>())
                pChild->setToolTip(QString());
        }

        std::function<void(r_int32)> m_fnModelSelected;
        std::function<void(bool)>    m_fnAutoToggled;
        std::function<void()>        m_fnAddModel;
        std::function<void()>        m_fnDeleteCustom;
        std::function<void()>        m_fnEditCustom;

    protected:
        bool eventFilter(QObject* pObj, QEvent* pEvent) override
        {
            QWidget* pRow = qobject_cast<QWidget*>(pObj);
            if (!pRow)
                return QFrame::eventFilter(pObj, pEvent);

            if (pEvent->type() == QEvent::MouseButtonPress)
            {
                // 编辑自定义模型按钮
                if (pRow->property("edit_custom").toBool())
                {
                    if (m_fnEditCustom) m_fnEditCustom();
                    close();
                    return true;
                }

                // 删除自定义模型按钮
                if (pRow->property("delete_custom").toBool())
                {
                    if (m_fnDeleteCustom) m_fnDeleteCustom();
                    close();
                    return true;
                }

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
                // 编辑按钮悬停 → 图标变主题色
                if (pRow->property("edit_custom").toBool())
                {
                    CLabel* pLbl = qobject_cast<CLabel*>(pRow);
                    if (pLbl)
                    {
                        const QPixmap* pix = TK_SVG_PIXMAP(SVG_EDIT, CLR_PrimaryNormal);
                        if (pix && !pix->isNull()) pLbl->setPixmap(pix->scaled(14, 14, Qt::KeepAspectRatio, Qt::SmoothTransformation));
                    }
                    return true;
                }
                // 删除按钮悬停 → 图标变红
                if (pRow->property("delete_custom").toBool())
                {
                    CLabel* pLbl = qobject_cast<CLabel*>(pRow);
                    if (pLbl)
                    {
                        const QPixmap* pix = TK_SVG_PIXMAP(SVG_CLOSE, CLR_StatusDanger);
                        if (pix && !pix->isNull()) pLbl->setPixmap(pix->scaled(14, 14, Qt::KeepAspectRatio, Qt::SmoothTransformation));
                    }
                    return true;
                }
                if (pRow->objectName() == "ai_add_row" || !m_bAuto)
                    applyRowHover(pRow, true);
            }
            else if (pEvent->type() == QEvent::Leave)
            {
                // 编辑按钮离开 → 恢复原色
                if (pRow->property("edit_custom").toBool())
                {
                    CLabel* pLbl = qobject_cast<CLabel*>(pRow);
                    if (pLbl)
                    {
                        const QPixmap* pix = TK_SVG_PIXMAP(SVG_EDIT, CLR_TXT_DisableNormal);
                        if (pix && !pix->isNull()) pLbl->setPixmap(pix->scaled(14, 14, Qt::KeepAspectRatio, Qt::SmoothTransformation));
                    }
                    return true;
                }
                // 删除按钮离开 → 恢复原色
                if (pRow->property("delete_custom").toBool())
                {
                    CLabel* pLbl = qobject_cast<CLabel*>(pRow);
                    if (pLbl)
                    {
                        const QPixmap* pix = TK_SVG_PIXMAP(SVG_CLOSE, CLR_TXT_DisableNormal);
                        if (pix && !pix->isNull()) pLbl->setPixmap(pix->scaled(14, 14, Qt::KeepAspectRatio, Qt::SmoothTransformation));
                    }
                    return true;
                }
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
                "  border-radius: 12px;"
                "}"
                "QWidget#ai_auto_row {"
                "  background: transparent; border: none;"
                "}"
                "QFrame#ai_divider {"
                "  background-color: %3;"
                "  border: none; margin: 0 10px;"
                "}"
                "QFrame#ai_group_line {"
                "  background-color: %3;"
                "  border: none;"
                "}"
                "QLabel#ai_auto_label {"
                "  font-size: 14px; font-weight: 600;"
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
                "QLabel#ai_add_text {"
                "  font-size: 13px;"
                "  color: %5; background: transparent; border: none;"
                "}"
            ).arg(
                TK_CLR(CLR_PopupBase).name(),          // %1 popup bg
                TK_CLR(CLR_PopupBorder).name(),         // %2 border
                TK_CLR(CLR_LINE_SPILTTER).name(),       // %3 divider
                TK_CLR(CLR_TXT_Normal).name(),          // %4 normal text
                TK_CLR(CLR_TXT_DetailsNormal).name()    // %5 details text
            ));
        }

        void applyRowHover(QWidget* pRow, bool bHover)
        {
            if (bHover)
            {
                bool bCanHover = (pRow->objectName() == "ai_add_row") ||
                                 (pRow->objectName() == "ai_model_row" && !m_bAuto);
                if (bCanHover)
                {
                    pRow->setStyleSheet(
                        QString("QWidget#ai_model_row, QWidget#ai_add_row {"
                                "  background-color: %1; border-radius: 4px;"
                                "  margin: 1px 4px;"
                                "}")
                            .arg(TK_CLR(CLR_BasicHover).name()));
                }
            }
            else
            {
                pRow->setStyleSheet(
                    "QWidget#ai_model_row, QWidget#ai_add_row {"
                    "  background: transparent; border: none; margin: 0;"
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
                // 不 disable 行，仅改文字颜色，保证子控件（编辑/删除按钮）始终可见
                CLabel* pName = pRow->findChild<CLabel*>("ai_model_name");
                if (pName)
                    pName->setStyleSheet(
                        QString("font-size: 13px; color: %1; background: transparent; border: none;")
                            .arg(qsColor));
            }
            updateCheckMarks();
        }

        void updateCheckMarks()
        {
            const QPixmap* pixGreen = TK_SVG_PIXMAP(SVG_SELECT, CLR_basics_Green);
            for (int i = 0; i < m_checkLabels.size(); ++i)
            {
                CLabel* pCheck = m_checkLabels[i];
                if (!pCheck) continue;
                bool bShouldShow = !m_bAuto && (AI_MODEL_GPT_4O + i == m_nSelectedModel);
                if (bShouldShow && pixGreen && !pixGreen->isNull())
                    pCheck->setPixmap(pixGreen->scaled(14, 14, Qt::KeepAspectRatio, Qt::SmoothTransformation));
                else
                    pCheck->setPixmap(QPixmap());
            }
        }

        r_int32          m_nSelectedModel;
        bool             m_bAuto;
        QString          m_qsCustomName;
        bool             m_bHasCustomModel;
        CToggleSwitch*   m_pToggle;
        CLabel*          m_pDeleteLabel;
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
            , m_pIconLabel(nullptr)
            , m_pModelBtn(nullptr)
            , m_pSettingsBtn(nullptr)
            , m_pClearBtn(nullptr)
            , m_pCloseBtn(nullptr)
            , m_nCurrentModel(AI_MODEL_GPT_4O)
            , m_bAutoMode(true)
        {}

        CAiModelBar*     impl;
        CLabel*          m_pTitleLabel;
        CLabel*          m_pIconLabel;
        CModelBtn*       m_pModelBtn;
        CPushButton*     m_pSettingsBtn;
        CPushButton*     m_pClearBtn;
        CPushButton*     m_pCloseBtn;
        r_int32          m_nCurrentModel;
        bool             m_bAutoMode;
        QString          m_qsCustomDisplayName;
    };

    CAiModelBar::CAiModelBar(QWidget* pParent)
        : CWidget("ai_model_bar", pParent)
    {
        impl = boost::make_shared<CAiModelBarPrivate>(this);

        setObjectName("ai_model_bar");
        setFixedHeight(44);

        QHBoxLayout* pLayout = new QHBoxLayout(this);
        pLayout->setContentsMargins(12, 4, 10, 4);
        pLayout->setSpacing(4);

        // AI Logo 图标（宽幅 logo，替代文字）
        {
            const QPixmap* pixIcon = TK_SVG_PIXMAP(
                QStringLiteral(":/ai_widget/image/svg/AiWidget/tk_img_ai_assistant.svg"),
                CLR_PrimaryNormal);
            if (pixIcon && !pixIcon->isNull())
            {
                QPixmap scaled = pixIcon->scaledToHeight(24, Qt::SmoothTransformation);
                CLabel* pIconLabel = new CLabel(this);
                pIconLabel->setPixmap(scaled);
                pIconLabel->setFixedSize(scaled.width(), scaled.height());
                pIconLabel->setAlignment(Qt::AlignCenter);
                impl->m_pIconLabel = pIconLabel;
            }
        }

        // 模型选择按钮（自绘下拉箭头）
        impl->m_pModelBtn = new CModelBtn(this);
        impl->m_pModelBtn->setText(QStringLiteral("Auto"));
        impl->m_pModelBtn->setMinimumWidth(210);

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
        impl->m_pCloseBtn->setFixedSize(26, 26);

        if (impl->m_pIconLabel)
            pLayout->addWidget(impl->m_pIconLabel, 0, Qt::AlignVCenter);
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

        CAiModelPopup* pPopup = new CAiModelPopup(impl->m_nCurrentModel, impl->m_bAutoMode, impl->m_qsCustomDisplayName, this);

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

        pPopup->m_fnDeleteCustom = [this]() {
            impl->m_bAutoMode = true;
            impl->m_nCurrentModel = AI_MODEL_GPT_4O;
            impl->m_qsCustomDisplayName.clear();
            impl->m_pModelBtn->setText(QStringLiteral("Auto"));
            emit customModelDeleted();
        };

        pPopup->m_fnEditCustom = [this]() {
            emit editCustomModel();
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
            if (nModel == AI_MODEL_CUSTOM && !impl->m_qsCustomDisplayName.isEmpty())
                impl->m_pModelBtn->setText(impl->m_qsCustomDisplayName);
            else
                impl->m_pModelBtn->setText(aiModelDisplayName(nModel));
        }
    }

    void CAiModelBar::setCustomModelDisplayName(const QString& qsName)
    {
        if (!impl)
            return;
        impl->m_qsCustomDisplayName = qsName;
        if (impl->m_nCurrentModel == AI_MODEL_CUSTOM && !impl->m_bAutoMode && impl->m_pModelBtn)
            impl->m_pModelBtn->setText(qsName);
    }

    QString CAiModelBar::buildStyleSheet()
    {
        QColor clrPrimary = TK_CLR(CLR_PrimaryNormal);
        QColor clrPrimaryHover = TK_CLR(CLR_PrimaryHover);
        // 渐变背景：从工具栏色到稍深
        QColor clrGradStart = TK_CLR(CLR_Toolbar_Base);
        QColor clrGradEnd = clrGradStart.darker(115);

        return QString(
            "QWidget#ai_model_bar {"
            "  background-color: qlineargradient(x1:0, y1:0, x2:1, y2:0,"
            "    stop:0 %1, stop:1 %2);"
            "  border-bottom: 1px solid %3;"
            "}"
            "QLabel#ai_title_label {"
            "  color: %4;"
            "  font-size: 15px;"
            "  font-weight: bold;"
            "  padding: 2px 0px;"
            "  border-radius: 4px;"
            "}"
            "QPushButton#ai_model_btn {"
            "  background-color: %5;"
            "  border: 1px solid %6;"
            "  border-radius: 6px;"
            "  color: %4;"
            "  font-size: 12px;"
            "  padding: 4px 12px;"
            "}"
            "QPushButton#ai_model_btn:hover {"
            "  background-color: %8;"
            "}"
            "QPushButton#ai_model_btn:pressed {"
            "  background-color: %7;"
            "  color: #FFFFFF;"
            "}"
            "QPushButton#ai_settings_btn, QPushButton#ai_clear_btn {"
            "  background-color: transparent;"
            "  border: none;"
            "  border-radius: 6px;"
            "  color: %9;"
            "  font-size: 12px;"
            "  padding: 5px 12px;"
            "}"
            "QPushButton#ai_settings_btn:hover, QPushButton#ai_clear_btn:hover {"
            "  background-color: %8;"
            "  color: %4;"
            "}"
            "QPushButton#ai_settings_btn:pressed, QPushButton#ai_clear_btn:pressed {"
            "  background-color: %7;"
            "  color: #FFFFFF;"
            "}"
            "QPushButton#ai_close_btn {"
            "  background-color: transparent;"
            "  border: none;"
            "  border-radius: 6px;"
            "  color: %9;"
            "  font-size: 12px;"
            "}"
            "QPushButton#ai_close_btn:hover {"
            "  background-color: %8;"
            "  color: %4;"
            "}"
        ).arg(
            clrGradStart.name(),                     // %1 - gradient start
            clrGradEnd.name(),                       // %2 - gradient end
            TK_CLR(CLR_LINE_SPILTTER).name(),        // %3 - bottom border
            clrPrimary.name(),                       // %4 - title text (主题蓝)
            TK_CLR(CLR_BasicBase).name(),            // %5 - model btn bg
            TK_CLR(CLR_BasicBorder).name(),          // %6 - model btn border
            clrPrimary.name(),                       // %7 - pressed accent
            TK_CLR(CLR_BasicHover).name(),           // %8 - hover bg
            TK_CLR(CLR_TXT_DetailsNormal).name()     // %9 - btn text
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
