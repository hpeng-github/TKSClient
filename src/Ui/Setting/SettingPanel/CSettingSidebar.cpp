#include "CSettingSidebar.h"
#include <QWidget/BaseWidget/CWidgetList.h>
#include <QWidget/BaseWidget/CLabel.h>
#include <UiResource/CThemeManager.h>
#include <UiEvent/eventDef.h>
#include <QPainter>
#include <QMouseEvent>

namespace tkc
{
    /************************************************************************/
    /* 自定义分类按钮 — 左对齐文字 + 选中左指示条，paintEvent 自绘           */
    /************************************************************************/
    class CSettingCategoryBtn : public tkb::CWidget
    {
    public:
        CSettingCategoryBtn(r_int32 nID, const QString& text, QWidget* parent)
            : tkb::CWidget("setting_cat_btn", parent)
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

        bool isChecked() const { return m_bChecked; }

    protected:
        void paintEvent(QPaintEvent* e) override
        {
            tkb::CWidget::paintEvent(e);

            QPainter p(this);

            // 背景：hover 极浅 tint，选中无额外背景（靠左指示条区分）
            if (m_bHover && !m_bChecked)
            {
                p.fillRect(rect(), QColor(0, 0, 0, 12));
            }

            // 选中左指示条（直角 3px 竖线，和第一版 QSS border-left 一致）
            if (m_bChecked)
            {
                QColor indicator = TK_CLR(tkb::CLR_Nav_Indicator);
                p.setPen(Qt::NoPen);
                p.setBrush(indicator);
                p.drawRect(QRect(0, 0, 3, height()));
            }

            // 文字
            QColor textColor = m_bChecked
                ? TK_CLR(tkb::CLR_Nav_Indicator)
                : TK_CLR(tkb::CLR_TXT_Normal);

            QFont f = font();
            f.setPixelSize(13);
            if (m_bChecked) f.setBold(true);
            p.setFont(f);
            p.setPen(textColor);

            // 左对齐，选中时 padding-left 补偿指示条宽度
            r_int32 nPad = m_bChecked ? 21 : 24;
            p.drawText(QRect(nPad, 0, width() - nPad - 8, height()),
                       Qt::AlignLeft | Qt::AlignVCenter, m_text);
        }

        void mousePressEvent(QMouseEvent* e) override
        {
            if (e->button() == Qt::LeftButton)
            {
                deliverEvent(tkb::EVT_PUSH_BUTTON_CLICKED, m_nID, 0, "", this);
            }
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
        r_int32         m_nID;
        QString     m_text;
        bool        m_bChecked;
        bool        m_bHover;
    };

    /************************************************************************/
    /* CSettingSidebar                                                      */
    /************************************************************************/
    CSettingSidebar::CSettingSidebar(QWidget* parent)
        : tkb::CWidget("setting_sidebar", parent)
        , m_pLayout(nullptr)
    {
        setBackgroundColor(tkb::CLR_BasicBase);
        setFixedWidth(180);
        resize(180, 100);

        m_pLayout = new tkb::CWidgetList(Qt::Vertical, this);
        m_pLayout->setSpacing(2);
        m_pLayout->setMargin(0, 20, 0, 20);

        // 标题
        tkb::CLabel* pTitle = new tkb::CLabel("设置", m_pLayout);
        QFont titleFont = pTitle->font();
        titleFont.setPointSize(14);
        titleFont.setBold(true);
        pTitle->setFont(titleFont);
        pTitle->setStyleSheet("padding-left: 24px;");
        pTitle->resize(180, 24);
        m_pLayout->addFixedWidget(pTitle, tkb::WAC_FILL);
        m_pLayout->addFixedSpace(12);

        // stretch 把分类按钮推到底部
        m_pLayout->addStretchSpace(1);

        // 分类按钮
        const QString catNames[] = { "通用", "外观", "行情", "交易", "快捷键", "关于" };

        for (r_int32 i = 0; i < SETTING_CAT_COUNT; ++i)
        {
            CSettingCategoryBtn* pBtn = new CSettingCategoryBtn(ID_CAT_GENERAL + i, catNames[i], m_pLayout);
            pBtn->setFixedHeight(36);
            pBtn->resize(180, 36);
            m_pLayout->addFixedWidget(pBtn, tkb::WAC_FILL);
            m_catButtons.append(pBtn);
        }

        // 默认选中第一个
        static_cast<CSettingCategoryBtn*>(m_catButtons[0])->setChecked(true);
        setInnerStretchWidget(m_pLayout);
    }

    CSettingSidebar::~CSettingSidebar()
    {
    }

    void CSettingSidebar::paintEvent(QPaintEvent* e)
    {
        tkb::CWidget::paintEvent(e);

        // 右边框分隔线（和第一版 QSS border-right 一致）
        QPainter p(this);
        QColor clrBorder = TK_CLR(tkb::CLR_LINE_SPILTTER);
        p.setPen(QPen(clrBorder, 1));
        p.drawLine(QPoint(width() - 1, 0), QPoint(width() - 1, height()));
    }

    void CSettingSidebar::selectCategory(r_int32 nIndex)
    {
        if (nIndex < 0 || nIndex >= m_catButtons.size())
            return;
        for (r_int32 i = 0; i < m_catButtons.size(); ++i)
        {
            CSettingCategoryBtn* pBtn = static_cast<CSettingCategoryBtn*>(m_catButtons[i]);
            pBtn->setChecked(i == nIndex);
        }
    }

}
