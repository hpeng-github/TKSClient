#include "CLabel.h"
#include <utils_ui/IUiPrivate.h>

namespace tkb
{
    /************************************************************************/
    /* class CLabelPrivate                                                  */
    /************************************************************************/
    class CLabelPrivate : public IUiPrivate
    {
    public:
        CLabelPrivate(CLabel* _public)
            : _this(_public)
            , m_bElided(false)
            , m_eElideMode(Qt::ElideNone)
        {

        }

        CLabel*                     _this;
        bool                        m_bElided;
        QString                     m_qsText;
        Qt::TextElideMode           m_eElideMode;

        void elideText(r_int32 nWidth)
        {
            if (Qt::ElideNone == m_eElideMode)
            {
                return;
            }

            QFontMetrics fm = _this->fontMetrics();
            QString qsTemp = fm.elidedText(m_qsText, m_eElideMode, nWidth - _this->margin() * 2 - _this->indent());
            if (qsTemp == "…")
            {
                qsTemp = m_qsText.at(0);
            }
            bool bWasElided = m_bElided;
            m_bElided = qsTemp != m_qsText;
            if (bWasElided != m_bElided)
            {
                _this->CLabel::deliverEvent(EVT_LABEL_ELIDED_CHANGED);
            }
            _this->CEventWidgetT<QLabel>::setText(qsTemp);
        }
    };

    /************************************************************************/
    /* class CLabel                                                         */
    /************************************************************************/
    CLabel::CLabel(QWidget* parent /*= nullptr*/, Qt::WindowFlags f/* = Qt::WindowFlags()*/)
        : CLabel("", parent, f)
    {
        
    }

    CLabel::CLabel(const QString& qsText, QWidget* parent /*= nullptr*/, Qt::WindowFlags f /*= Qt::WindowFlags()*/)
        : CEventWidgetT<QLabel>(parent, f)
    {
        _this = boost::make_shared<CLabelPrivate>(this);
        _this->m_qsText = qsText;

        CEventWidgetT<QLabel>::setText(qsText);

#ifndef QT_NO_TOOLTIP
        setToolTip(qsText);
#else
        Q_UNUSED(qsText);
#endif
    }

    CLabel::~CLabel()
    {

    }

    QSize CLabel::sizeHint() const
    {
#if (QT_VERSION >= QT_VERSION_CHECK(5, 15, 0))
        bool bHasPixmap = !pixmap(Qt::ReturnByValue).isNull();
#else
        bool bHasPixmap = (nullptr != pixmap());
#endif
        if (bHasPixmap || Qt::ElideNone == _this->m_eElideMode)
        {
            return QLabel::sizeHint();
        }

        const QFontMetrics& fm = fontMetrics();
#if (QT_VERSION >= QT_VERSION_CHECK(5, 11, 0))
        QSize sz(fm.horizontalAdvance(_this->m_qsText), QLabel::sizeHint().height());
#else
        QSize sz(fm.width(_this->m_qsText), QLabel::sizeHint().height());
#endif
        return sz;
    }

    QSize CLabel::minimumSizeHint() const
    {
#if (QT_VERSION >= QT_VERSION_CHECK(5, 15, 0))
        bool bHasPixmap = !pixmap(Qt::ReturnByValue).isNull();
#else
        bool bHasPixmap = (nullptr != pixmap());
#endif
        if (bHasPixmap || Qt::ElideNone == _this->m_eElideMode)
        {
            return QLabel::minimumSizeHint();
        }

        const QFontMetrics& fm = fontMetrics();
#if (QT_VERSION >= QT_VERSION_CHECK(5, 11, 0))
        QSize sz(fm.horizontalAdvance(_this->m_qsText.left(2) + "…"), fm.height());
#else
        QSize sz(fm.width(_this->m_qsText.left(2) + "…"), fm.height());
#endif
        return sz;
    }

    QString CLabel::text() const
    {
        return _this->m_qsText;
    }

    void CLabel::setText(const QString& qsText)
    {
        _this->m_qsText = qsText;
        if (Qt::ElideNone == _this->m_eElideMode)
        {
            CEventWidgetT<QLabel>::setText(qsText);
        }
        else
        {
#ifndef QT_NO_TOOLTIP
            setToolTip(qsText);
#else
            Q_UNUSED(qsText);
#endif
            _this->elideText(size().width());
        }
    }

    Qt::TextElideMode CLabel::elideMode() const
    {
        return _this->m_eElideMode;
    }

    void CLabel::setElideMode(Qt::TextElideMode eMode)
    {
        _this->m_eElideMode = eMode;
        _this->elideText(size().width());
    }

    bool CLabel::isElided() const
    {
        return _this->m_bElided;
    }

    void CLabel::resizeEvent(QResizeEvent* e)
    {
        CEventWidgetT<QLabel>::resizeEvent(e);
        if (nullptr != e && Qt::ElideNone != _this->m_eElideMode)
        {
            _this->elideText(e->size().width());
        }
    }

    void CLabel::mouseReleaseEvent(QMouseEvent* e)
    {
        CEventWidgetT<QLabel>::mouseReleaseEvent(e);
        if (e->button() != Qt::LeftButton)
        {
            return;
        }

        deliverEvent(EVT_LABEL_CLICKED);
    }

    void CLabel::mouseDoubleClickEvent(QMouseEvent* e)
    {
        Q_UNUSED(e)
        CEventWidgetT<QLabel>::mouseDoubleClickEvent(e);

        deliverEvent(EVT_LABEL_DOUBLE_CLICKED);
    }
}