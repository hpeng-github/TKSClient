#include "QuoteFunc.h"
#include <fmt/format.h>
#include <utils/Func/commonFunc.h>

namespace tkq
{
    string stockKey(const string& strMarket, const string& strCode)
    {
        return FMT("{0}{1}", strMarket, strCode);
    }

    string stockKey(const tku::HString& market, const string& strCode)
    {
        return FMT("{0}{1}", market.str, strCode);
    }

    r_uint64 stockHash(const string& strMarket, const string& strCode)
    {
        return tku::hash(stockKey(strMarket, strCode));
    }

    r_uint64 stockHash(const tku::HString& market, const string& strCode)
    {
        return tku::hash(stockKey(market, strCode));
    }

}