#include "CRelevanceWidget.h"

namespace tkc
{
    /************************************************************************/
    /* class CRelevanceWidgetPrivate                                        */
    /************************************************************************/
    class CRelevanceWidgetPrivate
    {
    public:
        CRelevanceWidgetPrivate(CRelevanceWidget* _this)
            : impl(_this)
        {

        }

        CRelevanceWidget*                           impl;
    };


    /************************************************************************/
    /* class CRelevanceWidget                                               */
    /************************************************************************/
    CRelevanceWidget::CRelevanceWidget(QWidget* parent /*= nullptr*/)
        : Super("relevance_widget")
    {
        impl = boost::make_shared<CRelevanceWidgetPrivate>(this);
    }

    CRelevanceWidget::~CRelevanceWidget()
    {

    }

    void CRelevanceWidget::setInstrument(const tks::CInstrumentDetailPtr& ptrIns)
    {

    }

    bool CRelevanceWidget::handleEvent(int nEventID, int nSenderID, r_uint64 uIntParam, QString qsParam, void* pParam)
    {
        return Super::handleEvent(nEventID, nSenderID, uIntParam, qsParam, pParam);
    }

    bool CRelevanceWidget::handleButtonClicked(int nSenderID, int uIntParam, QString qsParam, void* pParam)
    {
        return true;
    }

    void CRelevanceWidget::createUi()
    {

    }

}