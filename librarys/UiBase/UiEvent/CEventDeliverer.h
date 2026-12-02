/**
  *  定义父子控件之间简单的消息传递机制
  *
 **/

#ifndef __TKB_LIBRARYS_UIEVENT_CEVENTDELIVERER_H__
#define __TKB_LIBRARYS_UIEVENT_CEVENTDELIVERER_H__

namespace tkb
{
    class DLL_TRANS_UIEVENT CEventDeliverer
    {
    public:
        CEventDeliverer(CEventDeliverer* parent = nullptr);
        virtual ~CEventDeliverer();

    protected:
        void deliverEvent(
            r_int32 nEventID,
            r_int32 nSenderID = -1,
            r_uint64 uIntParam = -1,
            QString qsParam = "",
            void* pParam = nullptr
        );

        void nrDeliverEvent(
            r_int32 nEventID,
            r_int32 nSenderID = -1,
            r_uint64 uIntParam = -1,
            QString qsParam = "",
            void* pParam = nullptr
        );

        virtual bool handleEvent(
            r_int32 nEventID,
            r_int32 nSenderID = -1,
            r_uint64 uIntParam = -1,
            QString qsParam = "",
            void* pParam = nullptr
        );

        CEventDeliverer*              m_pParentDeliverer;
    };
    DLL_TRANS_UIEVENT CEventDeliverer *castEventDeliverer(QWidget* pWidget);
}
#endif
