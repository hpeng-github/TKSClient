#include "CMessageBox.h"
#include <QWidget/BaseWidget/CLabel.h>
#include <QWidget/BaseWidget/CPushButton.h>
#include <UiResource/CThemeManager.h>
#include <UiResource/CThemeDef.h>

#include <QtWidgets/qlayout.h>
#include <QtGui/qpalette.h>
#include <QtGui/qfont.h>

namespace tkb
{
    struct ButtonInfo
    {
        CMessageBox::StandardButton btn;
        QString qsText;
    };

    static ButtonInfo s_buttonInfos[] = {
        { CMessageBox::Ok,      QStringLiteral("确定") },
        { CMessageBox::Save,    QStringLiteral("保存") },
        { CMessageBox::Discard, QStringLiteral("不保存") },
        { CMessageBox::Cancel,  QStringLiteral("取消") },
        { CMessageBox::Yes,     QStringLiteral("是") },
        { CMessageBox::No,      QStringLiteral("否") },
    };

    static CPushButton* createButton(CMessageBox::StandardButton btn, QWidget* parent)
    {
        for (const auto& info : s_buttonInfos)
        {
            if (info.btn == btn)
            {
                CPushButton* pBtn = new CPushButton(0, parent);
                pBtn->setText(info.qsText);
                pBtn->setFixedSize(72, 30);
                pBtn->setCursor(Qt::PointingHandCursor);
                return pBtn;
            }
        }
        return nullptr;
    }

    CMessageBox::CMessageBox(const QString& title, const QString& text,
        StandardButtons buttons, StandardButton defaultButton, QWidget* parent)
        : CCustomDialog(13, 0, "", 15, 38, 15, 38, parent)
        , m_pMessageLabel(nullptr)
        , m_nResult(NoButton)
    {
        setWindowTitle(title);
        setupUi(text, buttons, defaultButton);
        applyThemeStyle();
    }

    void CMessageBox::setupUi(const QString& text, StandardButtons buttons, StandardButton defaultButton)
    {
        setFixedSize(380, 180);

        QVBoxLayout* pMain = new QVBoxLayout(this);
        pMain->setContentsMargins(24, 24, 24, 20);
        pMain->setSpacing(14);

        m_pMessageLabel = new CLabel(text, this);
        m_pMessageLabel->setWordWrap(true);
        pMain->addWidget(m_pMessageLabel);
        pMain->addStretch();

        QHBoxLayout* pBtnLayout = new QHBoxLayout();
        pBtnLayout->addStretch();

        StandardButton order[] = { Cancel, No, Discard, Save, Yes, Ok };
        for (StandardButton sb : order)
        {
            if (buttons & sb)
            {
                CPushButton* pBtn = createButton(sb, this);
                if (pBtn)
                {
                    if (sb == defaultButton)
                        pBtn->setDefault(true);
                    pBtnLayout->addWidget(pBtn);
                    QObject::connect(pBtn, &CPushButton::clicked, this, [this, sb]() {
                        onButtonClicked(sb);
                    });
                }
            }
        }

        pMain->addLayout(pBtnLayout);
    }

    void CMessageBox::applyThemeStyle()
    {
        QColor bg      = TK_CLR(CLR_WIDGET_Normal);
        QColor textClr = TK_CLR(CLR_TXT_Normal);

        QPalette pal = palette();
        pal.setColor(QPalette::Window, bg);
        setPalette(pal);

        if (m_pMessageLabel)
        {
            QFont f = m_pMessageLabel->font();
            f.setPixelSize(13);
            m_pMessageLabel->setFont(f);
            QPalette lpal = m_pMessageLabel->palette();
            lpal.setColor(QPalette::WindowText, textClr);
            m_pMessageLabel->setPalette(lpal);
        }
    }

    void CMessageBox::onButtonClicked(StandardButton btn)
    {
        m_nResult = btn;
        accept();
    }

    CMessageBox::StandardButton CMessageBox::question(QWidget* parent, const QString& title,
        const QString& text, StandardButtons buttons, StandardButton defaultButton)
    {
        CMessageBox dlg(title, text, buttons, defaultButton, parent);
        dlg.exec();
        return dlg.m_nResult;
    }

    CMessageBox::StandardButton CMessageBox::information(QWidget* parent, const QString& title,
        const QString& text, StandardButton defaultButton)
    {
        CMessageBox dlg(title, text, Ok, defaultButton, parent);
        dlg.exec();
        return dlg.m_nResult;
    }

    CMessageBox::StandardButton CMessageBox::warning(QWidget* parent, const QString& title,
        const QString& text, StandardButton defaultButton)
    {
        CMessageBox dlg(title, text, Ok, defaultButton, parent);
        dlg.exec();
        return dlg.m_nResult;
    }
}
