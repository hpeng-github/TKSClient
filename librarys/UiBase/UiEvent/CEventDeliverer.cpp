#include <UiEvent/CEventDeliverer.h>

namespace tkb
{
    CEventDeliverer::CEventDeliverer(CEventDeliverer* parent/* = nullptr*/)
        : m_pParentDeliverer(parent)
    {

    }

    CEventDeliverer::~CEventDeliverer()
    {

    }

    void CEventDeliverer::deliverEvent(
        r_int32 nEventID,
        r_int32 nSenderID /*= -1*/,
        r_uint64 uIntParam /*= -1*/,
        QString qsParam /*= ""*/,
        void* pParam /*= nullptr */)
    {
        if (nullptr != m_pParentDeliverer
            && !m_pParentDeliverer->handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam))
        {
            m_pParentDeliverer->deliverEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
        }
    }

    void CEventDeliverer::nrDeliverEvent(
        r_int32 nEventID,
        r_int32 nSenderID /*= -1*/,
        r_uint64 uIntParam /*= -1*/,
        QString qsParam /*= ""*/,
        void* pParam /*= nullptr */)
    {
        if (nullptr != m_pParentDeliverer)
        {
            m_pParentDeliverer->handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
        }
    }

    bool CEventDeliverer::handleEvent(
        r_int32 nEventID,
        r_int32 nSenderID /*= -1*/,
        r_uint64 uIntParam /*= -1*/,
        QString qsParam /*= ""*/,
        void* pParam /*= nullptr */
    )
    {
        return false;
    }

    CEventDeliverer* castEventDeliverer(QWidget* pWidget)
    {
        // 向上遍历 Qt 父级链，找到最近的 CEventDeliverer
        // （跳过 QScrollArea / CDockSplitter 等非 CEventDeliverer 中间件）
        while (pWidget)
        {
            CEventDeliverer* pDeliverer = dynamic_cast<CEventDeliverer*>(pWidget);
            if (pDeliverer)
                return pDeliverer;
            pWidget = pWidget->parentWidget();
        }
        return nullptr;
    }
}
