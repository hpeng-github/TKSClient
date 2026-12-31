#include "CImageWidget.h"
#include <UiResource/CImage.h>
#include <utils/Func/commonFunc.h>

namespace tkb
{
    /************************************************************************/
    /* class CImageWidget                                                   */
    /************************************************************************/
    CImageWidget::CImageWidget(r_int32 nID, const QString& qsImageName, QWidget* parent /*= nullptr*/)
    : CWidget("tk_imagewidget", parent)
        , c_nID(nID)
        , m_pImage(nullptr)
        , m_bClickable(false)
    {
        setImage(qsImageName);
        setAttribute(Qt::WA_TranslucentBackground);
        setBackgroundColor(CLR_NONE);  // 透明背景
    }

    CImageWidget::CImageWidget(r_int32 nID, const QString& qsImageName, r_int32 nXSplit1, r_int32 nXSplit2, r_int32 nYSplit1, r_int32 nYSplit2, QWidget* parent /*= nullptr*/)
        : CWidget("tk_imagewidget", parent)
        , c_nID(nID)
        , m_pImage(nullptr)
        , m_bClickable(false)
    {
        setImage(qsImageName, nXSplit1, nXSplit2, nYSplit1, nYSplit2);
        setAttribute(Qt::WA_TranslucentBackground);
        setBackgroundColor(CLR_NONE);  // 透明背景
    }

    CImageWidget::~CImageWidget()
    {
        tku::safeDeletePtr(m_pImage);
    }

    void CImageWidget::setImage(const QString& qsImageName)
    {
        if (!qsImageName.isEmpty())
        {
            tku::safeDeletePtr(m_pImage);
            m_pImage = new CImage(qsImageName);
            if (nullptr != m_pImage)
            {
                setFixedSize(m_pImage->getSize());
                update();
            }
        }
    }

    void CImageWidget::setImage(const QString& qsImageName, r_int32 nXSplit1, r_int32 nXSplit2, r_int32 nYSplit1, r_int32 nYSplit2)
    {
        if (!qsImageName.isEmpty())
        {
            tku::safeDeletePtr(m_pImage);
            m_pImage = new CJiuGongImage(qsImageName, nXSplit1, nXSplit2, nYSplit1, nYSplit2);
            if (nullptr != m_pImage)
            {
                update();
            }
        }
    }

    void CImageWidget::setPixmap(QPixmap pixmap)
    {
        if (nullptr == m_pImage)
        {
            m_pImage = new CImage(QString());
        }
        if (nullptr != m_pImage)
        {
            m_pImage->setPixmap(pixmap);
            setFixedSize(m_pImage->getSize());
            update();
        }
    }

    void CImageWidget::setClickable(bool bClickable)
    {
        m_bClickable = bClickable;

        setMouseTracking(bClickable);
        //setMouseEventRule(bClickable ? MER_BLOCK : MER_IGNORE);
    }

    void CImageWidget::leaveEvent(QEvent* e)
    {
        CWidget::leaveEvent(e);

        if (m_bClickable)
        {
            setCursor(Qt::ArrowCursor);
        }
    }

    void CImageWidget::enterEvent(QEnterEvent* e)
    {
        CWidget::enterEvent(e);
        if (m_bClickable)
        {
            setCursor(Qt::PointingHandCursor);
        }
    }

    void CImageWidget::paintEvent(QPaintEvent* e)
    {
        CWidget::paintEvent(e);

        if (nullptr != m_pImage)
        {
            QPainter painter(this);
            painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
            m_pImage->drawImage(&painter, rect());
        }
    }

    void CImageWidget::mousePressEvent(QMouseEvent* e)
    {
        CWidget::mousePressEvent(e);

        if (m_bClickable)
        {
            //deliverEvent(EVT_IMAGE_WIDGET_CLICKED, c_nID);
        }
    }

}