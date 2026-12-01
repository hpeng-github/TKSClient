/**
 * AUTO-GENERATED FILE
 * --------------------
 * This file was generated automatically by a Python script.
 * DO NOT MODIFY THIS FILE MANUALLY.
 * Any changes will be overwritten the next time the script runs.
 */

#ifndef __TK_TKS_QUOTESTRUCTS_DEF_H__
#define __TK_TKS_QUOTESTRUCTS_DEF_H__

#include "tks_QuoteStructs.h"


namespace tks
{
    class CInstrument;
    using CInstrumentPtr = boost::shared_ptr<CInstrument>;

    class CInstrumentDetailBase;
    using CInstrumentDetailBasePtr = boost::shared_ptr<CInstrumentDetailBase>;

    class CStockInstrumentDetail;
    using CStockInstrumentDetailPtr = boost::shared_ptr<CStockInstrumentDetail>;

    class CFutureInstrumentDetail;
    using CFutureInstrumentDetailPtr = boost::shared_ptr<CFutureInstrumentDetail>;

    class COptionInstrumentDetail;
    using COptionInstrumentDetailPtr = boost::shared_ptr<COptionInstrumentDetail>;

    class CInstrumentPriceBase;
    using CInstrumentPriceBasePtr = boost::shared_ptr<CInstrumentPriceBase>;

    class CStockInstrumentPrice;
    using CStockInstrumentPricePtr = boost::shared_ptr<CStockInstrumentPrice>;

    class CFutureInstrumentPrice;
    using CFutureInstrumentPricePtr = boost::shared_ptr<CFutureInstrumentPrice>;

    class CDailyKLine;
    using CDailyKLinePtr = boost::shared_ptr<CDailyKLine>;

    class CTimeShareKLine;
    using CTimeShareKLinePtr = boost::shared_ptr<CTimeShareKLine>;

    class CETFDetail;
    using CETFDetailPtr = boost::shared_ptr<CETFDetail>;

    using CInstrumentDetail = CStockInstrumentDetail;
    using CInstrumentDetailPtr = CStockInstrumentDetailPtr;

    using CInstrumentPrice = CStockInstrumentPrice;
    using CInstrumentPricePtr = CStockInstrumentPricePtr;
} // tks 
#endif // __TK_TKS_QUOTESTRUCTS_DEF_H__