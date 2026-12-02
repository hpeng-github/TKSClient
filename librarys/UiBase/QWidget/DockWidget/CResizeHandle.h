#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CRESIZEHANDLE_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CRESIZEHANDLE_H__

#include <QWidget/BaseWidget/CFrame.h>



namespace tkb
{
    TK_CLS_PTR_DECL(CResizeHandlePrivate)

    class DLL_TRANS_DOCKWIDGET CResizeHandle : public CFrame
    {
        Q_OBJECT
        Q_DISABLE_COPY(CResizeHandle)
        Q_PROPERTY(bool opaqueResize READ opaqueResize WRITE setOpaqueResize)
        TK_CLS_IMPL_DECL(CResizeHandlePrivate, CFrame)

    public:
        CResizeHandle(Qt::Edge eHandlePosition, QWidget* parent);
        virtual ~CResizeHandle();

        virtual QSize sizeHint() const override;

        Qt::Edge handlePosition() const;
        void setHandlePosition(Qt::Edge eHandlePosition);

        bool isResizing() const;
        bool opaqueResize() const;
        Qt::Orientation orientation() const;

        void setMinResizeSize(r_int32 nMinSize);
        void setMaxResizeSize(r_int32 nMaxSize);
        void setOpaqueResize(bool opaque = true);

    protected:
        void mouseMoveEvent(QMouseEvent* e) override;
        void mousePressEvent(QMouseEvent* e) override;
        void mouseReleaseEvent(QMouseEvent* e) override;

    }; // class CResizeHandle
} // namespace tkb
//-----------------------------------------------------------------------------
#endif // __TKB_LIBRARY_CUSTOMWIDGET_CRESIZEHANDLE_H__
