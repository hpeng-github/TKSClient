/****************************************************************************
 *  @brief  ：k线相关数据
 *  @author  hxp
 *  @date   : 2025.10.24
 *  @notices：
 *     - 1.0：none
 ****************************************************************************/

#ifndef __TKB_LIBRARY_KLINEWIDGET_CKLINEDATAMODEL_H__
#define __TKB_LIBRARY_KLINEWIDGET_CKLINEDATAMODEL_H__

#include <Quote/tks_QuoteStructs_Def.h>

namespace tkb
{
    TK_CLS_PTR_DECL(CKLineDataModelPrivate);

    // 行情档口
    class CKLineDataModel
    {
        TK_CLS_IMPL_DECL(CKLineDataModelPrivate, CKLineDataModel);

    public:
        CKLineDataModel();
        virtual ~CKLineDataModel();

        void setInstrument(const tks::CStockInstrumentDetailPtr& ptrIns);

        r_int64 minDspIndex() const;
        r_int64 maxDspIndex() const;

    }; // class CKLineDataModel
    using CKLineDataModelQtr = QSharedPointer<CKLineDataModel>;
} // namespace tkb
#endif // __TKB_LIBRARY_KLINEWIDGET_CKLINEDATAMODEL_H__
