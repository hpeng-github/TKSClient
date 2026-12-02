#include "CKLineDataModel.h"
#include <Quote/tks_QuoteStructs.h>

namespace tkb
{
    /************************************************************************/
    /* class CKLineDataModelPrivate                                         */
    /************************************************************************/
    class CKLineDataModelPrivate
    {
    public:
        CKLineDataModelPrivate(CKLineDataModel* _this)
            : impl(_this)
            , m_nMinDspIndex(-1)
            , m_nMaxDspIndex(-1)
        {

        }

        CKLineDataModel*                            impl;
        r_int64                                     m_nMinDspIndex;
        r_int64                                     m_nMaxDspIndex;
    };


    /************************************************************************/
    /* class CKLineDataModel                                                */
    /************************************************************************/
    CKLineDataModel::CKLineDataModel()
    {
        impl = boost::make_shared<CKLineDataModelPrivate>(this);
    }

    CKLineDataModel::~CKLineDataModel()
    {

    }

    void CKLineDataModel::setInstrument(const tks::CStockInstrumentDetailPtr& ptrIns)
    {

    }

    r_int64 CKLineDataModel::minDspIndex() const
    {
        return impl->m_nMinDspIndex;
    }

    r_int64 CKLineDataModel::maxDspIndex() const
    {
        return impl->m_nMaxDspIndex;
    }

}