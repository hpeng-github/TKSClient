#include "CElidingLabel.h"
#include "CDockDef.h"
#include <QMouseEvent>


namespace tkb
{
    /************************************************************************/
    /* class CElidingLabelPrivate                                           */
    /************************************************************************/
    class CElidingLabelPrivate
    {
    public:
        CElidingLabelPrivate(CElidingLabel* _this) 
            : impl(_this)
            , m_bElided(false)
            , m_eElideMode(Qt::ElideNone)
        {
        
        }

        void elideText(r_int32 Width)
        {
            if (isModeElideNone())
            {
                return;
            }
            QFontMetrics fm = impl->fontMetrics();
            QString  str = fm.elidedText(m_qsText, m_eElideMode, Width - impl->margin() * 2 - impl->indent());
            if (str == "…")
            {
                str = m_qsText.at(0);
            }
            bool bWasElided = m_bElided;
            m_bElided = str != m_qsText;
            if (m_bElided != bWasElided)
            {
                Q_EMIT impl->sigElidedChanged(m_bElided);
            }
            impl->QLabel::setText(str);
        }

        bool isModeElideNone() const
        {
            return Qt::ElideNone == m_eElideMode;
        }

        CElidingLabel*                  impl;
        bool                            m_bElided;
        QString                         m_qsText;
        Qt::TextElideMode               m_eElideMode;
    }; // class CElidingLabelPrivate


    /************************************************************************/
    /* class CElidingLabel                                                  */
    /************************************************************************/
    CElidingLabel::CElidingLabel(QWidget* parent, Qt::WindowFlags f)
        : Super(parent, f)
    {
        impl = boost::make_shared<CElidingLabelPrivate>(this);
    }

    CElidingLabel::CElidingLabel(const QString& qsText, QWidget* parent, Qt::WindowFlags f)
        : Super(qsText, parent, f)
    {
        impl = boost::make_shared<CElidingLabelPrivate>(this);
        impl->m_qsText = qsText;
        tkb::setToolTip(this, qsText);
    }

    CElidingLabel::~CElidingLabel()
    {

    }

    Qt::TextElideMode CElidingLabel::elideMode() const
    {
        return impl->m_eElideMode;
    }

    void CElidingLabel::setElideMode(Qt::TextElideMode mode)
    {
        impl->m_eElideMode = mode;
        impl->elideText(size().width());
    }

    bool CElidingLabel::isElided() const
    {
        return impl->m_bElided;
    }

    void CElidingLabel::mouseReleaseEvent(QMouseEvent* e)
    {
        Super::mouseReleaseEvent(e);
        if (e->button() != Qt::LeftButton)
        {
            return;
        }

        Q_EMIT sigClicked();
    }

    void CElidingLabel::mouseDoubleClickEvent(QMouseEvent* e)
    {
        Q_UNUSED(e)
            Q_EMIT sigDoubleClicked();
        Super::mouseDoubleClickEvent(e);
    }

    void CElidingLabel::resizeEvent(QResizeEvent* e)
    {
        if (!impl->isModeElideNone())
        {
            impl->elideText(e->size().width());
        }
        Super::resizeEvent(e);
    }

    QSize CElidingLabel::minimumSizeHint() const
    {
#if (QT_VERSION >= QT_VERSION_CHECK(5, 15, 0))
        bool bHasPixmap = !pixmap(Qt::ReturnByValue).isNull();
#else
        bool bHasPixmap = (pixmap() != nullptr);
#endif
        if (bHasPixmap || impl->isModeElideNone())
        {
            return QLabel::minimumSizeHint();
        }
        const QFontMetrics& fm = fontMetrics();
#if (QT_VERSION >= QT_VERSION_CHECK(5, 11, 0))
        QSize size(fm.horizontalAdvance(impl->m_qsText.left(2) + "…"), fm.height());
#else
        QSize size(fm.width(impl->m_qsText.left(2) + "…"), fm.height());
#endif
        return size;
    }

    QSize CElidingLabel::sizeHint() const
    {
#if (QT_VERSION >= QT_VERSION_CHECK(5, 15, 0))
        bool bHasPixmap = !pixmap(Qt::ReturnByValue).isNull();
#else
        bool bHasPixmap = (pixmap() != nullptr);
#endif
        if (bHasPixmap || impl->isModeElideNone())
        {
            return QLabel::sizeHint();
        }
        const QFontMetrics& fm = fontMetrics();
#if (QT_VERSION >= QT_VERSION_CHECK(5, 11, 0))
        QSize size(fm.horizontalAdvance(impl->m_qsText), QLabel::sizeHint().height());
#else
        QSize size(fm.width(impl->m_qsText), QLabel::sizeHint().height());
#endif
        return size;
    }

    void CElidingLabel::setText(const QString& qsText)
    {
        impl->m_qsText = qsText;
        if (impl->isModeElideNone())
        {
            Super::setText(qsText);
        }
        else
        {
            tkb::setToolTip(this, qsText);
            impl->elideText(this->size().width());
        }
    }

    QString CElidingLabel::text() const
    {
        return impl->m_qsText;
    }
} // namespace tkb
// EOF ClickableLabel.cpp
