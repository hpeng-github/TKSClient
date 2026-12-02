#include "CGeneralTabControl.h"
#include <utils_ui/commonFunc.h>
#include <UiResource/CThemeManager.h>

namespace tkb
{
    /************************************************************************/
    /* class CGeneralTabPagePrivate                                         */
    /************************************************************************/
    class CGeneralTabPagePrivate
    {
    public:
        CGeneralTabPagePrivate(CGeneralTabPage* _this)
            : impl(_this)
            , m_aligns(ALN_NONE)
            , m_pWidget(NULL)
            , m_nID(-1)
            , m_nTabLeft(0)
        {

        }
        CGeneralTabPage*                                impl;
        r_int32                                             m_nID;
        r_int32                                             m_nTabLeft;
        EAligns                                         m_aligns;
        QWidget*                                        m_pWidget;
        CSimpleText                                     m_text;
        CSpaceInfo                                      m_headerTextSpace;
        CSpaceInfo                                      m_widgetSpace;
    };


    /************************************************************************/
    /* class CGeneralTabPage                                                */
    /************************************************************************/
    CGeneralTabPage::CGeneralTabPage(EAligns aligns, QWidget* parent/* = nullptr*/)
        : Super("general_tab_page", parent)
    {
        impl = boost::make_shared<CGeneralTabPagePrivate>(this);
        impl->m_aligns = aligns;

        setAttribute(Qt::WA_TranslucentBackground);
    }

    CGeneralTabPage::~CGeneralTabPage()
    {

    }

    void CGeneralTabPage::setWidget(QWidget* pWidget)
    {
        impl->m_pWidget = pWidget;

        if (NULL != impl->m_pWidget)
        {
            setChild(impl->m_pWidget);
            impl->m_pWidget->show();
            resetLayout(size());
        }
    }

    QWidget* CGeneralTabPage::widget()
    {
        return impl->m_pWidget;
    }

    void CGeneralTabPage::setID(r_int32 nID)
    {
        impl->m_nID = nID;
    }

    r_int32 CGeneralTabPage::id() const
    {
        return impl->m_nID;
    }

    void CGeneralTabPage::moveTab(r_int32 nLeft)
    {
        impl->m_nTabLeft = nLeft;
        update();
    }

    r_int32 CGeneralTabPage::tabLeft() const
    {
        return impl->m_nTabLeft;
    }

    void CGeneralTabPage::setText(const QString& qsText)
    {
        impl->m_text.m_qsText = qsText;
    }

    void CGeneralTabPage::setTextColor(tkb::EThemeColor color)
    {
        impl->m_text.m_textColor = color;
    }

    void CGeneralTabPage::setHeaderSpace(r_int32 nLeftSpace, r_int32 nTopSpace, r_int32 nRightSpace, r_int32 nBottomSpace)
    {
        impl->m_headerTextSpace.m_nLeft = nLeftSpace;
        impl->m_headerTextSpace.m_nTop = nTopSpace;
        impl->m_headerTextSpace.m_nRight = nRightSpace;
        impl->m_headerTextSpace.m_nBottom = nBottomSpace;
    }

    void CGeneralTabPage::setWidgetSpace(r_int32 nLeftSpace, r_int32 nTopSpace, r_int32 nRightSpace, r_int32 nBottomSpace)
    {
        impl->m_widgetSpace.m_nLeft = nLeftSpace;
        impl->m_widgetSpace.m_nTop = nTopSpace;
        impl->m_widgetSpace.m_nRight = nRightSpace;
        impl->m_widgetSpace.m_nBottom = nBottomSpace;
    }

    r_int32 CGeneralTabPage::tabWidth() const
    {
        r_int32 nBtnWidth = 0;

        return impl->m_headerTextSpace.m_nLeft
            + impl->m_text.getSize().width()
            + nBtnWidth
            + impl->m_headerTextSpace.m_nRight;
    }

    r_int32 CGeneralTabPage::tabHeight() const
    {
        return impl->m_headerTextSpace.m_nTop
            + impl->m_text.getSize().height()
            + impl->m_headerTextSpace.m_nBottom;
    }

    void CGeneralTabPage::paintEvent(QPaintEvent* e)
    {
        QPainter painter(this);
        painter.save();
        painter.setPen(QPen(*TK_COLOR_CST(backgroundColor())));

        r_int32 nHeaderWidth = tabWidth();
        r_int32 nHeaderHeight = tabHeight();
        if (impl->m_aligns & ALN_TOP)
        {
            QRectF rcTabHeader(impl->m_nTabLeft, 0, nHeaderWidth, nHeaderHeight);

            painter.drawLine(rcTabHeader.bottomRight(), rcTabHeader.topRight());
            painter.drawLine(rcTabHeader.bottomLeft(), QPointF(width(), rcTabHeader.bottom()));
        }
        else if (impl->m_aligns & ALN_BOTTOM)
        {

        }

        QRect rtText = getTabHeaderRect();
        rtText.setLeft(rtText.left() + impl->m_headerTextSpace.m_nLeft);
        impl->m_text.drawText(&painter, rtText, Qt::TextSingleLine | Qt::AlignLeft | Qt::AlignVCenter);
        painter.restore();
    }

    void CGeneralTabPage::resetLayout(QSize size)
    {
        r_int32 nTabHeight = tabHeight();
        if (impl->m_aligns & ALN_TOP)
        {
            if (NULL != impl->m_pWidget)
            {
                impl->m_pWidget->setGeometry(
                    impl->m_widgetSpace.m_nLeft,
                    impl->m_widgetSpace.m_nTop + nTabHeight + 1,
                    size.width() - impl->m_widgetSpace.m_nLeft - impl->m_widgetSpace.m_nRight,
                    size.height() - impl->m_widgetSpace.m_nTop - impl->m_widgetSpace.m_nBottom - nTabHeight
                );
            }
        }
        else if (impl->m_aligns & ALN_BOTTOM)
        {
            if (NULL != impl->m_pWidget)
            {
                impl->m_pWidget->setGeometry(
                    impl->m_widgetSpace.m_nLeft,
                    impl->m_widgetSpace.m_nTop,
                    size.width() - impl->m_widgetSpace.m_nLeft - impl->m_widgetSpace.m_nRight,
                    size.height() - impl->m_widgetSpace.m_nTop - impl->m_widgetSpace.m_nBottom - nTabHeight
                );
            }
        }
    }

    QRect CGeneralTabPage::getTabHeaderRect() const
    {
        r_int32 nWidth = tabWidth();
        r_int32 nHeight = tabHeight();
        if (impl->m_aligns & ALN_TOP)
        {
            return QRect(tabLeft(), 0, nWidth, nHeight);
        }
        else if (impl->m_aligns & ALN_BOTTOM)
        {
            return QRect(tabLeft(), height() - nHeight, nWidth, nHeight);
        }
        return QRect(0, 0, 0, 0);
    }


    /************************************************************************/
    /* class CGeneralTabControlPrivate                                      */
    /************************************************************************/
    class CGeneralTabControlPrivate
    {
    public:
        CGeneralTabControlPrivate(CGeneralTabControl* _this)
            : impl(_this)
            , m_nCurrentTabIndex(0)
            , m_nTabHeaderSpace(0)
        {

        }

        CGeneralTabControl*                         impl;
        r_int32                                         m_nCurrentTabIndex;
        r_int32                                         m_nTabHeaderSpace;
        QVector<CGeneralTabPage*>                   m_vTabPages;
    };

    /************************************************************************/
    /* class CGeneralTabControl                                             */
    /************************************************************************/
    CGeneralTabControl::CGeneralTabControl(QWidget* parent /*= nullptr*/)
        : Super("general_tab_control", parent)
    {
        impl = boost::make_shared<CGeneralTabControlPrivate>(this);
    }

    CGeneralTabControl::~CGeneralTabControl()
    {

    }

    void CGeneralTabControl::addTabPage(CGeneralTabPage* pPage)
    {
        insertTabPage(impl->m_vTabPages.size(), pPage);
    }

    void CGeneralTabControl::insertTabPage(r_int32 idx, CGeneralTabPage* pPage)
    {
        if (NULL != pPage)
        {
            impl->m_vTabPages.insert(idx, pPage);
            pPage->show();

            resetLayout(size());

            setCurrentTab(0);
        }
    }

    void CGeneralTabControl::removeTabPage(r_int32 idx)
    {
        if (idx >= 0 && idx < impl->m_vTabPages.size())
        {
            CGeneralTabPage* pPage = impl->m_vTabPages[idx];
            pPage->hide();
            impl->m_vTabPages.remove(idx);
            safeDeleteQObject(pPage);

            resetLayout(size());
            if (idx < impl->m_vTabPages.size())
            {
                setCurrentTab(idx);
            }
            else
            {
                setCurrentTab(idx - 1);
            }
        }
    }

    void CGeneralTabControl::removeTabPage(CGeneralTabPage* pPage)
    {
        for (r_int32 idx = 0; idx < impl->m_vTabPages.size(); ++idx)
        {
            CGeneralTabPage* pPage = impl->m_vTabPages[idx];
            if (pPage == pPage)
            {
                removeTabPage(idx);
                break;
            }
        }
    }

    void CGeneralTabControl::setCurrentTab(r_int32 idx)
    {
        resetTabHeader();

        for (r_int32 nIndex = 0; nIndex < impl->m_vTabPages.size(); ++nIndex)
        {
            CGeneralTabPage* pPage = impl->m_vTabPages[nIndex];
            if (!pPage)
            {
                continue;
            }

            if (NULL != impl->m_vTabPages[nIndex])
            {
                if (idx == pPage->id())
                {
                    pPage->raise();
                    pPage->setActive(true);
                    if (NULL != pPage->widget())
                    {
                        pPage->widget()->show();
                    }
                }
                else
                {
                    pPage->setActive(false);
                    if (NULL != pPage->widget())
                    {
                        pPage->widget()->hide();
                    }
                }
            }
        }
        impl->m_nCurrentTabIndex = idx;
    }

    void CGeneralTabControl::setTabHeaderSpace(r_int32 nSpace)
    {
        impl->m_nTabHeaderSpace = nSpace;
    }

    void CGeneralTabControl::setHeaderSpace(r_int32 nLeftSpace, r_int32 nTopSpace, r_int32 nRightSpace, r_int32 nBottomSpace)
    {
        for (r_int32 nIndex = 0; nIndex < impl->m_vTabPages.size(); ++nIndex)
        {
            CGeneralTabPage* pPage = impl->m_vTabPages[nIndex];
            if (!pPage)
            {
                continue;
            }

            pPage->setHeaderSpace(nLeftSpace, nTopSpace, nRightSpace, nBottomSpace);
        }
    }

    void CGeneralTabControl::setWidgetSpace(r_int32 nLeftSpace, r_int32 nTopSpace, r_int32 nRightSpace, r_int32 nBottomSpace)
    {
        for (r_int32 nIndex = 0; nIndex < impl->m_vTabPages.size(); ++nIndex)
        {
            CGeneralTabPage* pPage = impl->m_vTabPages[nIndex];
            if (!pPage)
            {
                continue;
            }

            pPage->setWidgetSpace(nLeftSpace, nTopSpace, nRightSpace, nBottomSpace);
        }
    }

    void CGeneralTabControl::resetLayout(QSize sz)
    {
        for (r_int32 nIndex = 0; nIndex < impl->m_vTabPages.size(); ++nIndex)
        {
            CGeneralTabPage* pPage = impl->m_vTabPages[nIndex];
            if (!pPage)
            {
                continue;
            }

            pPage->setGeometry(0, 0, sz.width(), sz.height());
        }
    }

    void CGeneralTabControl::resetTabHeader()
    {
        r_int32 nLeft = 0;
        for (r_int32 nIndex = 0; nIndex < impl->m_vTabPages.size(); ++nIndex)
        {
            CGeneralTabPage* pPage = impl->m_vTabPages[nIndex];
            if (!pPage)
            {
                continue;
            }

            if (!pPage->isHidden())
            {
                pPage->setID(nIndex);
                pPage->moveTab(nLeft);
                nLeft += (pPage->tabWidth() + impl->m_nTabHeaderSpace);
            }
        }
    }

    r_int32 CGeneralTabControl::count()
    {
        return impl->m_vTabPages.size();
    }

    r_int32 CGeneralTabControl::index()
    {
        return impl->m_nCurrentTabIndex;
    }

    CGeneralTabPage* CGeneralTabControl::page(r_int32 idx)
    {
        return (idx >= 0 && idx < impl->m_vTabPages.size()) ? impl->m_vTabPages[idx] : NULL;
    }

    CGeneralTabPage* CGeneralTabControl::createPage(const QString& qsName, QWidget* pWidget, r_int32 nHSpace /*= 12*/, r_int32 nVSpace /*= 6*/)
    {
        CGeneralTabPage* pPage = new CGeneralTabPage(ALN_TOP, this);
        pPage->setText(qsName);
        pPage->setWidget(pWidget);
        pPage->setHeaderSpace(nHSpace, nVSpace, nHSpace, nVSpace);
        pPage->setBackgroundColor(backgroundColor());
        pPage->setTextColor(TK_CLR_2_CST(backgroundColor()));
        addTabPage(pPage);
        return pPage;
    }

}