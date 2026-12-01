#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CFLOATINGDRAGPREVIEW_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CFLOATINGDRAGPREVIEW_H__

#include "CFloatingPanel.h"

namespace tkb
{
    TK_CLS_PTR_DECL(CFloatingDragPreviewPrivate);

    class IDockableWidget;
    class CDockArea;

    class DLL_TRANS_DOCKWIDGET CFloatingDragPreview : public QWidget, public IFloatingWidget
    {
        Q_OBJECT

        TK_CLS_IMPL_DECL(CFloatingDragPreviewPrivate, QWidget);

    public:
        CFloatingDragPreview(IDockableWidget* pContent);
        CFloatingDragPreview(QWidget* pContent, QWidget* parent);
        CFloatingDragPreview(CDockArea* pContent);
        virtual ~CFloatingDragPreview();

        virtual bool eventFilter(QObject* watched, QEvent* event) override;
        virtual void startFloating(const QPoint& ptDragStartMouse, const QSize& size, EDragState dragState, QWidget* pMouseEventHandler) override;
        virtual void moveFloating() override;
        virtual void finishDragging() override;

        void cleanupAutoHidePanelWidget(EDockAreaState containerDropArea);

    Q_SIGNALS:
        void sigDraggingCanceled();

    private Q_SLOTS:
        void slotApplicationStateChanged(Qt::ApplicationState state);

    protected:
        virtual void paintEvent(QPaintEvent* e) override;
    };
} // namespace tkb
#endif // __TKB_LIBRARY_CUSTOMWIDGET_CFLOATINGDRAGPREVIEW_H__

