/****************************************************************************
 *  @brief  ：可拖动的分隔容器
 *  @author  hxp
 *  @date   : 2025.03.23
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKB_UI_QUOTEPANEL_CDRAGGABLECONTAINER_H__
#define __TKB_UI_QUOTEPANEL_CDRAGGABLECONTAINER_H__

#include <QWidget/BaseWidget/CWidgetList.h>

namespace tkb
{
    TK_CLS_PTR_DECL(CDraggableContainerPrivate)

    // 前项声明
    class DLL_TRANS_CUSTOMWIDGET CDraggableContainer : public tkb::CWidgetList
    {
        TK_CLS_IMPL_DECL(CDraggableContainerPrivate, tkb::CWidgetList)
    public:
        CDraggableContainer(Qt::Orientation ott, QWidget* parent = nullptr);
        virtual ~CDraggableContainer();


    protected:
        virtual void paintEvent(QPaintEvent* e) override;

        virtual bool handleEvent(r_int32 nEventID, r_int32 nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam) override;
        virtual bool handleButtonClicked(r_int32 nSenderID, r_int32 uIntParam, QString qsParam, void* pParam);

        r_int32 getSplitterCount() const;
        QRect getSplitterDragRect(r_int32 idx, r_int32 nSplitWidth) const;
    }; // class CDraggableContainer
} // namespace tkb
#endif // __TKB_UI_QUOTEPANEL_CDRAGGABLECONTAINER_H__
