#ifndef __TKB_LIBRARY_BASEWIDGET_CLABEL_H__
#define __TKB_LIBRARY_BASEWIDGET_CLABEL_H__

#include <QtWidgets/qlabel.h>
#include <UiEvent/CEventWidgetT.h>
#include <utils_ui/commonStruct.h>
#include <UiResource/IUiResourceHandler.h>

namespace tkb
{
    class CLabelPrivate;
    using CLabelPrivatePtr = boost::shared_ptr<CLabelPrivate>;

    class DLL_TRANS_BASEWIDGET CLabel : public CEventWidgetT<QLabel>, public IUiResourceHandler
    {
        Q_OBJECT
    private:
        CLabelPrivatePtr _this;
        friend class CLabelPrivate;

    public:
        CLabel(QWidget* parent = nullptr, Qt::WindowFlags f = Qt::WindowFlags());
        CLabel(const QString& qsText, QWidget* parent = nullptr, Qt::WindowFlags f = Qt::WindowFlags());
        virtual ~CLabel();

        virtual QSize sizeHint() const override;
        virtual QSize minimumSizeHint() const override;

        QString text() const;
        void setText(const QString& qsText);

        /**
         * Returns the text elide mode.
         * The default mode is ElideNone
         */
        Qt::TextElideMode elideMode() const;

        /**
         * Sets the text elide mode
         */
        void setElideMode(Qt::TextElideMode eMode);

        /**
         * This function indicates whether the text on this label is currently elided
         */
        bool isElided() const;

    protected:
        virtual void resizeEvent(QResizeEvent* e) override;
        virtual void mouseReleaseEvent(QMouseEvent* e) override;
        virtual void mouseDoubleClickEvent(QMouseEvent* e) override;
    };
}
#endif