#include "CSplitContainer.h"
#include <QWidget/BaseWidget/CPushButton.h>

namespace tkb
{
    enum
    {
        ID_BTN_FRONT = 0,
        ID_BTN_AFTER = 1,
    };

    /************************************************************************/
    /* class CSplitterPrivate                                        */
    /************************************************************************/
    class CSplitterPrivate
    {
    public:
        CSplitterPrivate(CSplitter* _this)
            : impl(_this)
            , m_nWidth(1)
            , m_nMargin(3)
            , m_bDraggable(true)
            , m_direction(CSplitter::AFTER)
            , m_orientation(Qt::Horizontal)
            , m_pBtnFront(nullptr)
            , m_pBtnAfter(nullptr)
        {

        }

        CSplitter*                                  impl;
        r_int32                                         m_nWidth;
        r_int32                                         m_nMargin;
        bool                                        m_bDraggable;
        CSplitter::Direction                        m_direction;
        Qt::Orientation                             m_orientation;
        CPushButton*                                m_pBtnFront;
        CPushButton*                                m_pBtnAfter;
    };


    /************************************************************************/
    /* class CSplitter                                                      */
    /************************************************************************/
    CSplitter::CSplitter(Qt::Orientation orientation, Direction direction, QWidget* parent /*= nullptr*/)
        : CWidget("spliter", parent)
    {
        impl = boost::make_shared<CSplitterPrivate>(this);
        impl->m_orientation = orientation;
        impl->m_direction = direction;

        if (Qt::Horizontal == impl->m_orientation)
        {
            impl->m_pBtnFront = new CPushButton(ID_BTN_FRONT, "tk_img_splitter_btn_left", this);
            impl->m_pBtnAfter = new CPushButton(ID_BTN_AFTER, "tk_img_splitter_btn_right", this);
        }
        else
        {
            impl->m_pBtnFront = new CPushButton(ID_BTN_FRONT, "tk_img_splitter_btn_up",this);
            impl->m_pBtnAfter = new CPushButton(ID_BTN_AFTER, "tk_img_splitter_btn_down", this);
        }

        setCursorByDraggable();
        setSplitterWidth(1);

        if (nullptr != impl->m_pBtnFront && !(impl->m_direction & FRONT))
        {
            impl->m_pBtnFront->hide();
        }
        if (nullptr != impl->m_pBtnAfter && !(impl->m_direction & AFTER))
        {
            impl->m_pBtnAfter->hide();
        }
    }

    CSplitter::~CSplitter()
    {

    }

    void CSplitter::setDraggable(bool bDraggable)
    {
        if (bDraggable != impl->m_bDraggable)
        {
            impl->m_bDraggable = bDraggable;
            setCursorByDraggable();
        }
    }

    r_int32 CSplitter::splitterWidth() const
    {
        return impl->m_nWidth;
    }

    void CSplitter::setSplitterWidth(r_int32 nWidth)
    {
        if (nWidth != impl->m_nWidth)
        {
            impl->m_nWidth = nWidth;
            if (Qt::Horizontal == impl->m_orientation)
            {
                resize(nWidth + impl->m_nMargin * 2, height());
            }
            else if (Qt::Vertical == impl->m_orientation)
            {
                resize(width(), nWidth + impl->m_nMargin * 2);
            }
        }
    }

    bool CSplitter::isOpen() const
    {
        TK_NULL(impl->m_pBtnFront, false);
        TK_NULL(impl->m_pBtnAfter, false);

        if (impl->m_direction & FRONT)
        {
            return !impl->m_pBtnFront->isHidden();
        }
        else
        {
            return !impl->m_pBtnAfter->isHidden();
        }
    }

    void CSplitter::openClose(bool bOpen)
    {
        TK_NULL(impl->m_pBtnAfter);
        TK_NULL(impl->m_pBtnFront);

        if (impl->m_direction & FRONT)
        {
            impl->m_pBtnFront->setEnabled(bOpen);
            impl->m_pBtnFront->setVisible(bOpen);
            impl->m_pBtnAfter->setEnabled(!bOpen);
            impl->m_pBtnAfter->setVisible(!bOpen);
        }
        else
        {
            impl->m_pBtnFront->setEnabled(!bOpen);
            impl->m_pBtnFront->setVisible(!bOpen);
            impl->m_pBtnAfter->setEnabled(bOpen);
            impl->m_pBtnAfter->setVisible(bOpen);
        }

        if (!bOpen)
        {
            setCursor(Qt::ArrowCursor);
        }
        else
        {
            setCursorByDraggable();
        }
        resetLayout(size());
    }

    void CSplitter::setAdditionalMargin(r_int32 nMargin)
    {
        impl->m_nMargin = qMax(nMargin, 0);
        setSplitterWidth(impl->m_nWidth);
        resetLayout(size());
    }

    void CSplitter::paintEvent(QPaintEvent* e)
    {
        QPainter painter(this);

        if (impl->m_nWidth > 0)
        {
            /*QPen pen(*(TK_COLOR(m_nColorKey)));
            pen.setWidth(impl->m_nWidth);
            painter.setPen(pen);

            if (WST_HORIZONTAL == c_type)
            {
                r_int32 nX = width() / 2;
                if (!m_bFrontOpen)
                {
                    nX = m_nSplitterWidth / 2;
                }
                if (!m_bAfterOpen)
                {
                    nX = width() - m_nSplitterWidth + m_nSplitterWidth / 2;
                }
                painter.drawLine(nX, 0, nX, height());
            }
            else if (WST_VERTICAL == c_type)
            {
                r_int32 nY = height() / 2;
                if (!m_bFrontOpen)
                {
                    nY = m_nSplitterWidth / 2;
                }
                if (!m_bAfterOpen)
                {
                    nY = height() - m_nSplitterWidth + m_nSplitterWidth / 2;
                }
                painter.drawLine(0, nY, width(), nY);
            }*/
        }
    }

    void CSplitter::resizeEvent(QResizeEvent* e)
    {

    }

    void CSplitter::mousePressEvent(QMouseEvent* e)
    {

    }

    void CSplitter::mouseMoveEvent(QMouseEvent* e)
    {

    }

    void CSplitter::mouseReleaseEvent(QMouseEvent* e)
    {

    }

    void CSplitter::leaveEvent(QEvent* e)
    {

    }

    bool CSplitter::handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        return Super::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    void CSplitter::resetLayout(QSize size)
    {

    }

    void CSplitter::setCursorByDraggable()
    {
        if (impl->m_bDraggable)
        {
            if (Qt::Horizontal == impl->m_orientation)
            {
                setCursor(Qt::SplitHCursor);
            }
            else if (Qt::Vertical == impl->m_orientation)
            {
                setCursor(Qt::SplitVCursor);
            }
        }
        else
        {
            setCursor(Qt::ArrowCursor);
        }
    }


    /************************************************************************/
    /* class CSplitContainerPrivate                                        */
    /************************************************************************/
    class CSplitContainerPrivate
    {
    public:
        CSplitContainerPrivate(CSplitContainer* _this, r_int32 nID)
            : impl(_this)
            , c_nID(nID)
            , m_bDraggable(true)
            , m_direction(CSplitter::AFTER)
            , m_orientation(Qt::Horizontal)
            , m_pSplitter(nullptr)
            , m_pFrontWidget(nullptr)
            , m_pAfterWidget(nullptr)
            , m_nFrontLength(240)
        {

        }

        CSplitContainer*                            impl;
        const r_int32                                   c_nID;
        r_int32                                         m_nFrontLength;
        bool                                        m_bDraggable;
        CSplitter::Direction                        m_direction;
        Qt::Orientation                             m_orientation;
        CSplitter*                                  m_pSplitter;
        QWidget*                                    m_pFrontWidget;
        QWidget*                                    m_pAfterWidget;
    };


    /************************************************************************/
    /* class CSplitContainer                                                */
    /************************************************************************/
    CSplitContainer::CSplitContainer(r_int32 nID, Qt::Orientation ott, CSplitter::Direction direction, QWidget* parent/* = nullptr*/)
        : CWidget("tk_split_container", parent)
    {
        impl = boost::make_shared<CSplitContainerPrivate>(this, nID);
        impl->m_orientation = ott;
        impl->m_direction = direction;
        impl->m_pSplitter = new CSplitter(ott, direction, this);

        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }

    CSplitContainer::~CSplitContainer()
    {

    }

    void CSplitContainer::addWigets(QWidget* pFrontWidget, QWidget* pAfterWidget, r_int32 nFrontLength/* = 250*/)
    {
        impl->m_pFrontWidget = pFrontWidget;
        impl->m_pAfterWidget = pAfterWidget;
        impl->m_nFrontLength = nFrontLength;

        if (NULL != impl->m_pFrontWidget)
        {
            impl->m_pFrontWidget->setParent(this);
        }
        if (NULL != impl->m_pAfterWidget)
        {
            impl->m_pAfterWidget->setParent(this);
        }
        if (NULL != impl->m_pSplitter)
        {
            impl->m_pSplitter->raise();
        }
    }

    void CSplitContainer::setDraggable(bool bDraggable)
    {
        impl->m_bDraggable = bDraggable;

        TK_NULL(impl->m_pSplitter);
        impl->m_pSplitter->setDraggable(bDraggable);
    }

    void CSplitContainer::setSplitterVisible(bool bVisible)
    {
        TK_NULL(impl->m_pSplitter);
        impl->m_pSplitter->setVisible(bVisible);
    }

    bool CSplitContainer::isOpen() const
    {
        TK_NULL(impl->m_pSplitter, false);
        return impl->m_pSplitter->isOpen();
    }

    void CSplitContainer::openClose(bool bOpen)
    {
        TK_NULL(impl->m_pSplitter);
        impl->m_pSplitter->openClose(bOpen);

        resetLayout(size());
    }

    void CSplitContainer::paintEvent(QPaintEvent* e)
    {
        Super::paintEvent(e);
    }

    void CSplitContainer::resizeEvent(QResizeEvent* e)
    {
        TK_NULL(e);
        resetLayout(e->size());
    }

    void CSplitContainer::resetLayout(QSize sz)
    {
        if (!impl->m_pFrontWidget || !impl->m_pAfterWidget)
        {
            impl->m_pSplitter->setVisible(false);
            if (impl->m_pFrontWidget && impl->m_pAfterWidget)
            {
                return;
            }
        }

        r_int32 nSplitterWidth = 0;
        if (impl->m_pSplitter)
        {
            nSplitterWidth = impl->m_pSplitter->splitterWidth();
        }

        if (Qt::Horizontal == impl->m_orientation)
        {
            // 收起方向控件宽度
            r_int32 nFrontLength = isOpen() ? (impl->m_direction & CSplitter::FRONT ? impl->m_nFrontLength : sz.width() - impl->m_nFrontLength - nSplitterWidth) : 0;
            if (impl->m_pFrontWidget && impl->m_pAfterWidget)
            {
                impl->m_pFrontWidget->setGeometry(0, 0, nFrontLength, sz.height());
                impl->m_pAfterWidget->setGeometry(nFrontLength + nSplitterWidth, 0, sz.width() - nFrontLength, sz.height());
            }
            else
            {
                if (impl->m_pFrontWidget)
                {
                    impl->m_pFrontWidget->setGeometry(0, 0, sz.width(), sz.height());
                }
                else if (impl->m_pAfterWidget)
                {
                    impl->m_pAfterWidget->setGeometry(0, 0, sz.width(), sz.height());
                }
            }

            if (NULL != impl->m_pSplitter)
            {
                r_int32 nLeft = nFrontLength;
                nLeft = qMax(0, nLeft);
                impl->m_pSplitter->setGeometry(nLeft, 0, impl->m_pSplitter->width(), sz.height());
            }
        }
        else if (Qt::Vertical == impl->m_orientation)
        {
            r_int32 nFrontLength = isOpen() ? (impl->m_direction & CSplitter::FRONT ? impl->m_nFrontLength : sz.height() - impl->m_nFrontLength - nSplitterWidth) : 0;
            if (impl->m_pFrontWidget && impl->m_pAfterWidget)
            {
                impl->m_pFrontWidget->setGeometry(0, 0, sz.width(), nFrontLength);
                impl->m_pAfterWidget->setGeometry(0, nFrontLength, sz.width(), sz.height() - nFrontLength);
            }
            else
            {
                if (impl->m_pFrontWidget)
                {
                    impl->m_pFrontWidget->setGeometry(0, 0, sz.width(), sz.height());
                }
                else if (impl->m_pAfterWidget)
                {
                    impl->m_pAfterWidget->setGeometry(0, 0, sz.width(), sz.height());
                }
            }

            if (NULL != impl->m_pSplitter)
            {
                r_int32 nTop = nFrontLength/* - m_nMargin*/;
                nTop = qMax(0, nTop);
                nTop = qMin(nTop, sz.height() - impl->m_pSplitter->height());
                impl->m_pSplitter->setGeometry(0, nTop, sz.width(), impl->m_pSplitter->height());
            }
        }
    }

}
