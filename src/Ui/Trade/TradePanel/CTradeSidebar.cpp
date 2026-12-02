#include "CTradeSidebar.h"
#include <QWidget/BaseWidget/CWidgetList.h>
#include <QWidget/BaseWidget/CLabel.h>
#include <UiResource/CThemeManager.h>
#include <UiEvent/eventDef.h>
#include <QPainter>
#include <QMouseEvent>

namespace tkc
{
    // 自定义分类按钮（和 CSettingSidebar 中的 CSettingCategoryBtn 完全一致）
    class CTradeCategoryBtn : public tkb::CWidget
    {
    public:
        CTradeCategoryBtn(r_int32 nID, const QString& text, QWidget* parent)
            : tkb::CWidget("trade_cat_btn", parent)
            , m_nID(nID)
            , m_text(text)
            , m_bChecked(false)
            , m_bHover(false)
        {
            setCursor(Qt::PointingHandCursor);
            setMouseTracking(true);
        }

        void setChecked(bool bChecked)
        {
            if (m_bChecked != bChecked)
            {
                m_bChecked = bChecked;
                update();
            }
        }

    protected:
        void paintEvent(QPaintEvent* e) override
        {
            tkb::CWidget::paintEvent(e);

            QPainter p(this);

            if (m_bHover && !m_bChecked)
                p.fillRect(rect(), QColor(0, 0, 0, 12));

            if (m_bChecked)
            {
                QColor indicator = TK_CLR(tkb::CLR_Nav_Indicator);
                p.setPen(Qt::NoPen);
                p.setBrush(indicator);
                p.drawRect(QRect(0, 0, 3, height()));
            }

            QColor textColor = m_bChecked
                ? TK_CLR(tkb::CLR_Nav_Indicator)
                : TK_CLR(tkb::CLR_TXT_Normal);

            QFont f = font();
            f.setPixelSize(13);
            if (m_bChecked) f.setBold(true);
            p.setFont(f);
            p.setPen(textColor);

            r_int32 nPad = m_bChecked ? 21 : 24;
            p.drawText(QRect(nPad, 0, width() - nPad - 8, height()),
                       Qt::AlignLeft | Qt::AlignVCenter, m_text);
        }

        void mousePressEvent(QMouseEvent* e) override
        {
            if (e->button() == Qt::LeftButton)
                deliverEvent(tkb::EVT_PUSH_BUTTON_CLICKED, m_nID, 0, "", this);
            tkb::CWidget::mousePressEvent(e);
        }

        void enterEvent(QEnterEvent* e) override
        {
            m_bHover = true;
            update();
            tkb::CWidget::enterEvent(e);
        }

        void leaveEvent(QEvent* e) override
        {
            m_bHover = false;
            update();
            tkb::CWidget::leaveEvent(e);
        }

    private:
        r_int32     m_nID;
        QString m_text;
        bool    m_bChecked;
        bool    m_bHover;
    };

    /************************************************************************/
    /* CTradeSidebar                                                        */
    /************************************************************************/
    CTradeSidebar::CTradeSidebar(QWidget* parent)
        : tkb::CWidget("trade_sidebar", parent)
        , m_pLayout(nullptr)
    {
        setBackgroundColor(tkb::CLR_BasicBase);
        setFixedWidth(180);
        resize(180, 100);

        m_pLayout = new tkb::CWidgetList(Qt::Vertical, this);
        m_pLayout->setSpacing(2);
        m_pLayout->setMargin(0, 20, 0, 20);

        tkb::CLabel* pTitle = new tkb::CLabel("交易", m_pLayout);
        QFont titleFont = pTitle->font();
        titleFont.setPointSize(14);
        titleFont.setBold(true);
        pTitle->setFont(titleFont);
        pTitle->setStyleSheet("padding-left: 24px;");
        pTitle->resize(180, 24);
        m_pLayout->addFixedWidget(pTitle, tkb::WAC_FILL);
        m_pLayout->addFixedSpace(12);

        const QString catNames[] = { "账户总览", "持仓", "委托", "成交", "风控" };

        for (r_int32 i = 0; i < TRADE_CAT_COUNT; ++i)
        {
            CTradeCategoryBtn* pBtn = new CTradeCategoryBtn(ID_TRADE_ACCOUNT + i, catNames[i], m_pLayout);
            pBtn->setFixedHeight(36);
            pBtn->resize(180, 36);
            m_pLayout->addFixedWidget(pBtn, tkb::WAC_FILL);
            m_catButtons.append(pBtn);
        }

        static_cast<CTradeCategoryBtn*>(m_catButtons[0])->setChecked(true);

        m_pLayout->addStretchSpace(1);
        setInnerStretchWidget(m_pLayout);
    }

    CTradeSidebar::~CTradeSidebar()
    {
    }

    void CTradeSidebar::paintEvent(QPaintEvent* e)
    {
        tkb::CWidget::paintEvent(e);

        QPainter p(this);
        QColor clrBorder = TK_CLR(tkb::CLR_LINE_SPILTTER);
        p.setPen(QPen(clrBorder, 1));
        p.drawLine(QPoint(width() - 1, 0), QPoint(width() - 1, height()));
    }

    void CTradeSidebar::selectCategory(r_int32 nIndex)
    {
        if (nIndex < 0 || nIndex >= m_catButtons.size())
            return;
        for (r_int32 i = 0; i < m_catButtons.size(); ++i)
        {
            CTradeCategoryBtn* pBtn = static_cast<CTradeCategoryBtn*>(m_catButtons[i]);
            pBtn->setChecked(i == nIndex);
        }
    }

}
