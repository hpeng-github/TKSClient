/****************************************************************************
 *  @brief  ：分隔条及带分隔条的容器
 *  @author  hxp
 *  @date   : 2025.01.14
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CSPLITCONTAINER_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CSPLITCONTAINER_H__

#include <QWidget/BaseWidget/CWidget.h>

namespace tkb
{
    TK_CLS_PTR_DECL(CSplitterPrivate)
    TK_CLS_PTR_DECL(CSplitContainerPrivate)

    /**
     * 分隔条
     */
    class CSplitter : public CWidget
    {
        TK_CLS_IMPL_DECL(CSplitterPrivate, CWidget)
    public:
        enum Direction { FRONT = 1, AFTER = 2 }; // 向哪个方向收

        explicit CSplitter(Qt::Orientation orientation, Direction direction, QWidget* parent = nullptr);
        ~CSplitter();

        void setDraggable(bool bDraggable);

        r_int32 splitterWidth() const;
        void setSplitterWidth(r_int32 nWidth);

        bool isOpen() const;
        void openClose(bool bOpen);

        void setAdditionalMargin(r_int32 nMargin);

    protected:
        virtual void paintEvent(QPaintEvent* e) override;
        virtual void resizeEvent(QResizeEvent* e) override;
        virtual void mousePressEvent(QMouseEvent* e) override;
        virtual void mouseMoveEvent(QMouseEvent* e) override;
        virtual void mouseReleaseEvent(QMouseEvent* e) override;
        virtual void leaveEvent(QEvent* e) override;

        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;
        virtual void resetLayout(QSize size) override;

        void setCursorByDraggable();
    };


    /**
     * 带分隔条容器
     */
    class DLL_TRANS_CUSTOMWIDGET CSplitContainer : public CWidget
    {
        TK_CLS_IMPL_DECL(CSplitContainerPrivate, CWidget)
    public:
        explicit CSplitContainer(r_int32 nID, Qt::Orientation ott, CSplitter::Direction direction, QWidget* parent = nullptr);
        ~CSplitContainer();

        void addWigets(QWidget* pFrontWidget, QWidget* pAfterWidget, r_int32 nFrontLength = 250);

        void setDraggable(bool bDraggable);
        void setSplitterVisible(bool bVisible);

        bool isOpen() const;
        void openClose(bool bOpen);

    protected:
        virtual void paintEvent(QPaintEvent* e) override;
        virtual void resizeEvent(QResizeEvent* e) override;
        virtual void resetLayout(QSize sz) override;
    };
} // namespace tkb
#endif // __TKB_LIBRARY_CUSTOMWIDGET_CSPLITCONTAINER_H__

