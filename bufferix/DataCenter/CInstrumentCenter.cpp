#include "CInstrumentCenter.h"
#include <utils/Template/CAutoSingletonT.hpp>
#include <utils/Func/STLHelper.h>
#include <quoter/QuoteFunc.h>
#include <Quote/tks_QuoteStructs.h>
#include <utils/Log/CLogCenter.h>
#include <chrono>
#include <algorithm>

IMPL_AUTOSINGLETONT(tkd::CInstrumentCenter);

namespace tkd
{
    // 组合分类 key: majorKind(8bit) << 18 | market(8bit) << 10 | minorKind(10bit)
    static r_uint64 categoryKey(r_uint64 major, r_uint64 market, r_uint64 minor)
    {
        return (major << 18) | (market << 10) | minor;
    }

    /************************************************************************/
    /* class CInstrumentCenterPrivate                                       */
    /************************************************************************/
    class CInstrumentCenterPrivate
    {
    public:
        CInstrumentCenterPrivate(CInstrumentCenter* _this)
            : impl(_this)
        {

        }

        CInstrumentCenter*                                              impl;

        tku::RWMutex                                                m_mutex;
        boost::shared_ptr<const unordered_map<r_uint64, tks::CStockInstrumentDetailPtr> > m_pInstruments;

        // ── 期货合约存储 (独立于股票, 互不影响) ────────────────────
        boost::shared_ptr<const unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr> > m_pFutureInstruments;
        boost::signals2::signal<void()>                              m_sigFutureInstrumentsChanged;

        // 期货按市场独立存储 (IF/SF/DF/ZF/INE/GF 分批到达时互不覆盖)
        unordered_map<string, unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr> > m_futureInstrumentsByMarket;
        // 预构建的按交易所向量快照 (setFutureInstruments 末尾构建, getter 直接返回)
        unordered_map<string, boost::shared_ptr<const std::vector<tks::CFutureInstrumentDetailPtr> > > m_futureInstrumentsByExchangeVec;

        // 按市场独立存储 (SH/SZ 分批到达时互不覆盖)
        unordered_map<string, unordered_map<r_uint64, tks::CStockInstrumentDetailPtr> > m_instrumentsByMarket;

        // 预分桶索引 (setInstruments 时从全部市场重建, getInstrumentsByCategory 时查询)
        vector<tks::CStockInstrumentDetailPtr>                               m_allInstruments;  // filter==0 时返回
        unordered_map<r_uint64, vector<tks::CStockInstrumentDetailPtr> >      m_byMajorKind;     // key = majorKind
        unordered_map<r_uint64, vector<tks::CStockInstrumentDetailPtr> >      m_byCategory;      // key = categoryKey(major, market, minor)

        boost::signals2::signal<void()>                              m_sigInstrumentsChanged;
        boost::signals2::signal<void()>                              m_sigETFDataChanged;
        unordered_map<r_uint64, tks::CETFDetailPtr>                     m_etfDetails;
        // ETF 成分股: etfKey → 成分股列表
        unordered_map<r_uint64, vector<CInstrumentCenter::SETFComponentStock> > m_etfComponents;
        // 反向索引: stockKey → 包含该股票的 ETF key 列表
        unordered_map<r_uint64, vector<r_uint64> >                        m_stockToETFs;
        unordered_map<r_uint64, map<r_int32, tks::CDailyKLinePtr> >     m_klines;
        boost::signals2::signal<void(r_uint64)>                         m_sigDailyKLineChanged;
        unordered_map<r_uint64, vector<tks::CTimeShareKLinePtr> >       m_timeShareKLines;
        boost::signals2::signal<void(r_uint64, const string&, const string&)> m_sigTimeShareKLine;
        set<r_int64>                                                    m_stockTradeDates;
        r_int64                                                         m_nMaxStockTradeDate;
        boost::signals2::signal<void(r_int64)>                          m_sigStockTradeDateChanged;
        // 期货交易日 (独立于股票)
        set<r_int64>                                                    m_futureTradeDates;
        r_int64                                                         m_nMaxFutureTradeDate;
        boost::signals2::signal<void(r_int64)>                          m_sigFutureTradeDateChanged;
        // 全局最大交易日 (取股票/期货中最大的)
        r_int64                                                         m_nMaxGlobalTradeDate;
        boost::signals2::signal<void(r_int64)>                          m_sigGlobalTradeDateChanged;
        boost::signals2::signal<void(const string&, const string&, bool)>   m_sigTimeShareSubscribe;
        boost::signals2::signal<void(const string&, const string&, bool)>   m_sigDailyKLineSubscribe;
        boost::signals2::signal<void(const string&, const string&, r_int64, r_int64)> m_sigRequestDailyKLine;
        std::vector<SRequestStat>                                       m_requestStats;
    };


    /************************************************************************/
    /* class CInstrumentCenter                                              */
    /************************************************************************/
    CInstrumentCenter::CInstrumentCenter()
    {
        impl = boost::make_shared<CInstrumentCenterPrivate>(this);
        impl->m_nMaxStockTradeDate = 0;
        impl->m_nMaxFutureTradeDate = 0;
        impl->m_nMaxGlobalTradeDate = 0;
        impl->m_pInstruments = boost::make_shared<const unordered_map<r_uint64, tks::CStockInstrumentDetailPtr> >();
        impl->m_pFutureInstruments = boost::make_shared<const unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr> >();
    }

    CInstrumentCenter::~CInstrumentCenter()
    {

    }

    void CInstrumentCenter::setInstruments(const unordered_map<r_uint64, tks::CStockInstrumentDetailPtr>& instruments)
    {
        // 按市场分组: 本次输入只覆盖出现的市场, 其他市场不受影响
        unordered_map<string, unordered_map<r_uint64, tks::CStockInstrumentDetailPtr> > newByMarket;
        for (const pair<const r_uint64, tks::CStockInstrumentDetailPtr>& entry : instruments)
        {
            if (!entry.second) continue;
            const string& strMarket = entry.second->m_stock.m_strExchangeID;
            newByMarket[strMarket][entry.first] = entry.second;
        }

        // 替换出现的市场, 合并到已有分桶
        unordered_map<string, unordered_map<r_uint64, tks::CStockInstrumentDetailPtr> > merged;
        {
            tku::ReadLock lk(impl->m_mutex);
            merged = impl->m_instrumentsByMarket;
        }
        for (const pair<const string, unordered_map<r_uint64, tks::CStockInstrumentDetailPtr> >& mp : newByMarket)
            merged[mp.first] = mp.second;

        // 从全部市场重建预分桶索引 (锁外构建)
        vector<tks::CStockInstrumentDetailPtr> allInstruments;
        unordered_map<r_uint64, vector<tks::CStockInstrumentDetailPtr> > byMajorKind;
        unordered_map<r_uint64, vector<tks::CStockInstrumentDetailPtr> > byCategory;
        unordered_map<r_uint64, tks::CStockInstrumentDetailPtr> combined;

        for (const pair<const string, unordered_map<r_uint64, tks::CStockInstrumentDetailPtr> >& mp : merged)
        {
            for (const pair<const r_uint64, tks::CStockInstrumentDetailPtr>& entry : mp.second)
            {
                tks::CStockInstrumentDetailPtr ptrIns = entry.second;
                if (!ptrIns) continue;

                combined[entry.first] = ptrIns;
                allInstruments.push_back(ptrIns);

                tkq::SecurityType st(ptrIns->m_stock.m_uSecurityID);
                r_uint64 nMajor  = st.majorKind();
                r_uint64 nMarket = st.market();
                r_uint64 nMinor  = st.minorKind();

                byMajorKind[nMajor].push_back(ptrIns);
                byCategory[categoryKey(nMajor, nMarket, nMinor)].push_back(ptrIns);
            }
        }

        {
            tku::WriteLock lk(impl->m_mutex);
            impl->m_instrumentsByMarket.swap(merged);
            impl->m_pInstruments = boost::make_shared<const unordered_map<r_uint64, tks::CStockInstrumentDetailPtr> >(combined);
            impl->m_allInstruments.swap(allInstruments);
            impl->m_byMajorKind.swap(byMajorKind);
            impl->m_byCategory.swap(byCategory);
        }
        impl->m_sigInstrumentsChanged();
    }

    boost::signals2::connection CInstrumentCenter::connectInstrumentsChanged(std::function<void()> slot)
    {
        return impl->m_sigInstrumentsChanged.connect(slot);
    }

    boost::signals2::connection CInstrumentCenter::connectETFDataChanged(std::function<void()> slot)
    {
        return impl->m_sigETFDataChanged.connect(slot);
    }

    void CInstrumentCenter::notifyETFDataChanged()
    {
        impl->m_sigETFDataChanged();
    }

    tks::CStockInstrumentDetailPtr CInstrumentCenter::getInstrument(r_uint64 uKey) const
    {
        tku::ReadLock lk(impl->m_mutex);
        unordered_map<r_uint64, tks::CStockInstrumentDetailPtr>::const_iterator it = impl->m_pInstruments->find(uKey);
        return (it != impl->m_pInstruments->end()) ? it->second : tks::CStockInstrumentDetailPtr();
    }

    tks::CStockInstrumentDetailPtr CInstrumentCenter::getInstrument(const string& strMarket, const string& strCode) const
    {
        r_uint64 uKey = tkq::stockHash(strMarket, strCode);
        return getInstrument(uKey);
    }

    boost::shared_ptr<const unordered_map<r_uint64, tks::CStockInstrumentDetailPtr> > CInstrumentCenter::getInstruments() const
    {
        tku::ReadLock lk(impl->m_mutex);
        return impl->m_pInstruments;
    }

    boost::shared_ptr<const std::vector<tks::CStockInstrumentDetailPtr> > CInstrumentCenter::getInstrumentsByCategory(tkq::TKSecuClass filter) const
    {
        tku::ReadLock lk(impl->m_mutex);

        // filter==0: 返回全部
        if (filter == 0)
        {
            return boost::make_shared<const std::vector<tks::CStockInstrumentDetailPtr> >(impl->m_allInstruments);
        }

        tkq::SecurityType f(filter);
        r_uint64 nMajor  = f.majorKind();
        r_uint64 nMarket = f.market();
        r_uint64 nMinor  = f.minorKind();

        // 三字段全非零 → m_byCategory 直接取 O(1)
        if (nMajor != 0 && nMarket != 0 && nMinor != 0)
        {
            unordered_map<r_uint64, vector<tks::CStockInstrumentDetailPtr> >::const_iterator it =
                impl->m_byCategory.find(categoryKey(nMajor, nMarket, nMinor));
            if (it != impl->m_byCategory.end())
                return boost::make_shared<const std::vector<tks::CStockInstrumentDetailPtr> >(it->second);
            return boost::make_shared<const std::vector<tks::CStockInstrumentDetailPtr> >();
        }

        // 只 majorKind 非零 → m_byMajorKind 直接取 O(1)
        if (nMajor != 0 && nMarket == 0 && nMinor == 0)
        {
            unordered_map<r_uint64, vector<tks::CStockInstrumentDetailPtr> >::const_iterator it =
                impl->m_byMajorKind.find(nMajor);
            if (it != impl->m_byMajorKind.end())
                return boost::make_shared<const std::vector<tks::CStockInstrumentDetailPtr> >(it->second);
            return boost::make_shared<const std::vector<tks::CStockInstrumentDetailPtr> >();
        }

        // 部分字段 (majorKind + market 或 majorKind + minor) → 桶内过滤
        if (nMajor != 0)
        {
            unordered_map<r_uint64, vector<tks::CStockInstrumentDetailPtr> >::const_iterator it =
                impl->m_byMajorKind.find(nMajor);
            if (it != impl->m_byMajorKind.end())
            {
                const vector<tks::CStockInstrumentDetailPtr>& bucket = it->second;
                vector<tks::CStockInstrumentDetailPtr> result;
                result.reserve(bucket.size());
                for (size_t i = 0; i < bucket.size(); ++i)
                {
                    const tks::CStockInstrumentDetailPtr& ptrIns = bucket[i];
                    if (!ptrIns)
                        continue;
                    tkq::SecurityType st(ptrIns->m_stock.m_uSecurityID);
                    if (nMarket != 0 && st.market() != nMarket)
                        continue;
                    if (nMinor != 0 && st.minorKind() != nMinor)
                        continue;
                    result.push_back(ptrIns);
                }
                return boost::make_shared<const std::vector<tks::CStockInstrumentDetailPtr> >(result);
            }
        }

        return boost::make_shared<const std::vector<tks::CStockInstrumentDetailPtr> >();
    }

    // ── 期货合约存储 (独立于股票, 互不影响) ────────────────────────
    void CInstrumentCenter::setFutureInstruments(const unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr>& instruments)
    {
        // 按市场分组 (锁外)
        unordered_map<string, unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr> > newByMarket;
        for (const pair<const r_uint64, tks::CFutureInstrumentDetailPtr>& entry : instruments)
        {
            if (!entry.second) continue;
            newByMarket[entry.second->m_stock.m_strExchangeID][entry.first] = entry.second;
        }

        {
            tku::WriteLock lk(impl->m_mutex);

            // 全量替换受影响市场的桶 + vector 快照 (其他市场不受影响)
            for (const pair<const string, unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr> >& mp : newByMarket)
            {
                impl->m_futureInstrumentsByMarket[mp.first] = mp.second;

                boost::shared_ptr<std::vector<tks::CFutureInstrumentDetailPtr> > ptrVec =
                    boost::make_shared<std::vector<tks::CFutureInstrumentDetailPtr> >();
                ptrVec->reserve(mp.second.size());
                for (const pair<const r_uint64, tks::CFutureInstrumentDetailPtr>& entry : mp.second)
                    ptrVec->push_back(entry.second);
                impl->m_futureInstrumentsByExchangeVec[mp.first] = ptrVec;
            }

            // 从全部市场重建 flat map
            unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr> combined;
            for (const pair<const string, unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr> >& mp : impl->m_futureInstrumentsByMarket)
            {
                for (const pair<const r_uint64, tks::CFutureInstrumentDetailPtr>& entry : mp.second)
                    combined[entry.first] = entry.second;
            }
            impl->m_pFutureInstruments = boost::make_shared<const unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr> >(combined);
        }
        impl->m_sigFutureInstrumentsChanged();
    }

    tks::CFutureInstrumentDetailPtr CInstrumentCenter::getFutureInstrument(r_uint64 uKey) const
    {
        tku::ReadLock lk(impl->m_mutex);
        unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr>::const_iterator it = impl->m_pFutureInstruments->find(uKey);
        return (it != impl->m_pFutureInstruments->end()) ? it->second : tks::CFutureInstrumentDetailPtr();
    }

    tks::CFutureInstrumentDetailPtr CInstrumentCenter::getFutureInstrument(const string& strMarket, const string& strCode) const
    {
        r_uint64 uKey = tkq::stockHash(strMarket, strCode);
        return getFutureInstrument(uKey);
    }

    boost::shared_ptr<const unordered_map<r_uint64, tks::CFutureInstrumentDetailPtr> > CInstrumentCenter::getFutureInstruments() const
    {
        tku::ReadLock lk(impl->m_mutex);
        return impl->m_pFutureInstruments;
    }

    boost::shared_ptr<const std::vector<tks::CFutureInstrumentDetailPtr> >
    CInstrumentCenter::getFutureInstrumentsByExchange(const std::string& strExchange) const
    {
        tku::ReadLock lk(impl->m_mutex);
        unordered_map<string, boost::shared_ptr<const std::vector<tks::CFutureInstrumentDetailPtr> > >::const_iterator it =
            impl->m_futureInstrumentsByExchangeVec.find(strExchange);
        if (it != impl->m_futureInstrumentsByExchangeVec.end())
            return it->second;
        return boost::make_shared<const std::vector<tks::CFutureInstrumentDetailPtr> >();
    }

    boost::signals2::connection CInstrumentCenter::connectFutureInstrumentsChanged(std::function<void()> slot)
    {
        return impl->m_sigFutureInstrumentsChanged.connect(slot);
    }

    r_int32 CInstrumentCenter::getFutureInstrumentCount() const
    {
        tku::ReadLock lk(impl->m_mutex);
        return static_cast<r_int32>(impl->m_pFutureInstruments->size());
    }

    void CInstrumentCenter::setKLineDatas(const unordered_map<r_uint64, map<r_int32, tks::CDailyKLinePtr> >& klines)
    {
        vector<r_uint64> changedKeys;
        {
            tku::WriteLock lk(impl->m_mutex);
            impl->m_klines = klines;
            for (const std::pair<const r_uint64, map<r_int32, tks::CDailyKLinePtr> >& pair : klines)
                changedKeys.push_back(pair.first);
        }
        for (r_uint64 uKey : changedKeys)
            impl->m_sigDailyKLineChanged(uKey);
    }

    map<r_int32, tks::CDailyKLinePtr> CInstrumentCenter::getKLine(r_uint64 uKey) const
    {
        tku::ReadLock lk(impl->m_mutex);
        return tku::getMapValue(impl->m_klines, uKey, map<r_int32, tks::CDailyKLinePtr>());
    }

    map<r_int32, tks::CDailyKLinePtr> CInstrumentCenter::getKLine(const string& strMarket, const string& strCode) const
    {
        r_uint64 uKey = tkq::stockHash(strMarket, strCode);
        return getKLine(uKey);
    }

    void CInstrumentCenter::updateDailyKLines(const unordered_map<r_uint64, map<r_int32, tks::CDailyKLinePtr> >& klines)
    {
        // 锁内合并: 按 tradeDate 合并到已有 map, 不替换整个 stock 的数据
        vector<r_uint64> changedKeys;
        {
            tku::WriteLock lk(impl->m_mutex);
            for (const std::pair<const r_uint64, map<r_int32, tks::CDailyKLinePtr> >& pair : klines)
            {
                map<r_int32, tks::CDailyKLinePtr>& existing = impl->m_klines[pair.first];
                for (const std::pair<const r_int32, tks::CDailyKLinePtr>& datePair : pair.second)
                {
                    existing[datePair.first] = datePair.second;
                }
                changedKeys.push_back(pair.first);
            }
        }
        for (r_uint64 uKey : changedKeys)
            impl->m_sigDailyKLineChanged(uKey);
    }

    // ── 分时K线 ────────────────────────────────────────────────────
    void CInstrumentCenter::setTimeShareKLine(r_uint64 uKey, const vector<tks::CTimeShareKLinePtr>& klines)
    {
        string strMarket, strCode;
        {
            tku::WriteLock lk(impl->m_mutex);
            impl->m_timeShareKLines[uKey] = klines;
        }
        impl->m_sigTimeShareKLine(uKey, strMarket, strCode);
    }

    void CInstrumentCenter::updateTimeShareKLine(r_uint64 uKey, const vector<tks::CTimeShareKLinePtr>& klines)
    {
        string strMarket, strCode;
        {
            tku::WriteLock lk(impl->m_mutex);
            vector<tks::CTimeShareKLinePtr>& existing = impl->m_timeShareKLines[uKey];
            // 按 m_nTime 去重合并: 已有同时间的不替换, 新时间追加
            set<r_int64> existingTimes;
            for (const tks::CTimeShareKLinePtr& p : existing)
                existingTimes.insert(p->m_nTime);
            for (const tks::CTimeShareKLinePtr& p : klines)
            {
                if (!p) continue;
                if (existingTimes.find(p->m_nTime) == existingTimes.end())
                {
                    existing.push_back(p);
                    existingTimes.insert(p->m_nTime);
                }
            }
            // 保持时间有序
            std::sort(existing.begin(), existing.end(),
                [](const tks::CTimeShareKLinePtr& a, const tks::CTimeShareKLinePtr& b) {
                    return a->m_nTime < b->m_nTime;
                });
        }
        impl->m_sigTimeShareKLine(uKey, strMarket, strCode);
    }

    vector<tks::CTimeShareKLinePtr> CInstrumentCenter::getTimeShareKLine(r_uint64 uKey) const
    {
        tku::ReadLock lk(impl->m_mutex);
        unordered_map<r_uint64, vector<tks::CTimeShareKLinePtr> >::iterator it = impl->m_timeShareKLines.find(uKey);
        return (it != impl->m_timeShareKLines.end()) ? it->second : vector<tks::CTimeShareKLinePtr>();
    }

    vector<tks::CTimeShareKLinePtr> CInstrumentCenter::getTimeShareKLine(const string& strMarket, const string& strCode) const
    {
        r_uint64 uKey = tkq::stockHash(strMarket, strCode);
        return getTimeShareKLine(uKey);
    }

    boost::signals2::connection CInstrumentCenter::connectTimeShareKLine(
        std::function<void(r_uint64, const string&, const string&)> slot)
    {
        return impl->m_sigTimeShareKLine.connect(slot);
    }

    boost::signals2::connection CInstrumentCenter::connectDailyKLineChanged(std::function<void(r_uint64)> slot)
    {
        return impl->m_sigDailyKLineChanged.connect(slot);
    }

    void CInstrumentCenter::setStockTradeDates(const set<r_int64>& tradeDates)
    {
        tku::WriteLock lk(impl->m_mutex);
        impl->m_stockTradeDates = tradeDates;
        if (!impl->m_stockTradeDates.empty())
        {
            impl->m_nMaxStockTradeDate = *impl->m_stockTradeDates.rbegin();
        }
        // 更新全局最大交易日
        r_int64 nNewGlobal = std::max(impl->m_nMaxStockTradeDate, impl->m_nMaxFutureTradeDate);
        if (nNewGlobal != impl->m_nMaxGlobalTradeDate)
        {
            impl->m_nMaxGlobalTradeDate = nNewGlobal;
            lk.unlock();
            impl->m_sigGlobalTradeDateChanged(nNewGlobal);
        }
    }

    set<r_int64> CInstrumentCenter::getStockTradeDates() const
    {
        tku::ReadLock lk(impl->m_mutex);
        return impl->m_stockTradeDates;
    }

    r_int64 CInstrumentCenter::getMaxStockTradeDate() const
    {
        tku::ReadLock lk(impl->m_mutex);
        return impl->m_nMaxStockTradeDate;
    }

    void CInstrumentCenter::setMaxStockTradeDate(r_int64 nDate)
    {
        tku::WriteLock lk(impl->m_mutex);
        impl->m_nMaxStockTradeDate = nDate;
    }

    boost::signals2::connection CInstrumentCenter::connectStockTradeDateChanged(std::function<void(r_int64)> slot)
    {
        return impl->m_sigStockTradeDateChanged.connect(slot);
    }

    void CInstrumentCenter::notifyStockTradeDateChanged(r_int64 nDate)
    {
        tku::WriteLock lk(impl->m_mutex);
        if (impl->m_nMaxStockTradeDate == nDate)
            return;
        r_int64 nOld = impl->m_nMaxStockTradeDate;
        impl->m_nMaxStockTradeDate = nDate;
        // 检查全局最大交易日是否变化
        r_int64 nNewGlobal = std::max(impl->m_nMaxStockTradeDate, impl->m_nMaxFutureTradeDate);
        bool bGlobalChanged = (nNewGlobal != impl->m_nMaxGlobalTradeDate);
        if (bGlobalChanged)
            impl->m_nMaxGlobalTradeDate = nNewGlobal;
        lk.unlock();
        LOGI("[DATA] trade date changed: {} -> {}", nOld, nDate);
        impl->m_sigStockTradeDateChanged(nDate);
        if (bGlobalChanged)
        {
            LOGI("[DATA] global trade date changed to {}", nNewGlobal);
            impl->m_sigGlobalTradeDateChanged(nNewGlobal);
        }
    }

    void CInstrumentCenter::setFutureTradeDates(const set<r_int64>& tradeDates)
    {
        tku::WriteLock lk(impl->m_mutex);
        impl->m_futureTradeDates = tradeDates;
        if (!impl->m_futureTradeDates.empty())
        {
            impl->m_nMaxFutureTradeDate = *impl->m_futureTradeDates.rbegin();
        }
        // 更新全局最大交易日
        r_int64 nNewGlobal = std::max(impl->m_nMaxStockTradeDate, impl->m_nMaxFutureTradeDate);
        if (nNewGlobal != impl->m_nMaxGlobalTradeDate)
        {
            impl->m_nMaxGlobalTradeDate = nNewGlobal;
            lk.unlock();
            impl->m_sigGlobalTradeDateChanged(nNewGlobal);
        }
    }

    set<r_int64> CInstrumentCenter::getFutureTradeDates() const
    {
        tku::ReadLock lk(impl->m_mutex);
        return impl->m_futureTradeDates;
    }

    r_int64 CInstrumentCenter::getMaxFutureTradeDate() const
    {
        tku::ReadLock lk(impl->m_mutex);
        return impl->m_nMaxFutureTradeDate;
    }

    boost::signals2::connection CInstrumentCenter::connectFutureTradeDateChanged(std::function<void(r_int64)> slot)
    {
        return impl->m_sigFutureTradeDateChanged.connect(slot);
    }

    void CInstrumentCenter::notifyFutureTradeDateChanged(r_int64 nDate)
    {
        tku::WriteLock lk(impl->m_mutex);
        if (impl->m_nMaxFutureTradeDate == nDate)
            return;
        r_int64 nOld = impl->m_nMaxFutureTradeDate;
        impl->m_nMaxFutureTradeDate = nDate;
        // 检查全局最大交易日是否变化
        r_int64 nNewGlobal = std::max(impl->m_nMaxStockTradeDate, impl->m_nMaxFutureTradeDate);
        bool bGlobalChanged = (nNewGlobal != impl->m_nMaxGlobalTradeDate);
        if (bGlobalChanged)
            impl->m_nMaxGlobalTradeDate = nNewGlobal;
        lk.unlock();
        LOGI("[DATA] future trade date changed: {} -> {}", nOld, nDate);
        impl->m_sigFutureTradeDateChanged(nDate);
        if (bGlobalChanged)
        {
            LOGI("[DATA] global trade date changed to {}", nNewGlobal);
            impl->m_sigGlobalTradeDateChanged(nNewGlobal);
        }
    }

    r_int64 CInstrumentCenter::getMaxGlobalTradeDate() const
    {
        tku::ReadLock lk(impl->m_mutex);
        return impl->m_nMaxGlobalTradeDate;
    }

    boost::signals2::connection CInstrumentCenter::connectGlobalTradeDateChanged(std::function<void(r_int64)> slot)
    {
        return impl->m_sigGlobalTradeDateChanged.connect(slot);
    }

    boost::signals2::connection CInstrumentCenter::connectSubscribeTimeShare(
        std::function<void(const string&, const string&, bool)> slot)
    {
        return impl->m_sigTimeShareSubscribe.connect(slot);
    }

    void CInstrumentCenter::subscribeTimeShare(const string& strMarket, const string& strCode, bool bSubscribe)
    {
        impl->m_sigTimeShareSubscribe(strMarket, strCode, bSubscribe);
    }

    boost::signals2::connection CInstrumentCenter::connectRequestDailyKLine(
        std::function<void(const string&, const string&, r_int64, r_int64)> slot)
    {
        return impl->m_sigRequestDailyKLine.connect(slot);
    }

    void CInstrumentCenter::requestDailyKLine(const string& strMarket, const string& strCode, r_int64 nStartDate, r_int64 nEndDate)
    {
        impl->m_sigRequestDailyKLine(strMarket, strCode, nStartDate, nEndDate);
    }

    boost::signals2::connection CInstrumentCenter::connectSubscribeDailyKLine(
        std::function<void(const string&, const string&, bool)> slot)
    {
        return impl->m_sigDailyKLineSubscribe.connect(slot);
    }

    void CInstrumentCenter::subscribeDailyKLine(const string& strMarket, const string& strCode, bool bSubscribe)
    {
        impl->m_sigDailyKLineSubscribe(strMarket, strCode, bSubscribe);
    }

    void CInstrumentCenter::setETFList(const string& strMarket,
        const unordered_map<r_uint64, tks::CETFDetailPtr>& etfList)
    {
        tku::WriteLock lk(impl->m_mutex);
        for (const std::pair<const r_uint64, tks::CETFDetailPtr>& pair : etfList)
            impl->m_etfDetails[pair.first] = pair.second;
    }

    tks::CETFDetailPtr CInstrumentCenter::getETFDetail(r_uint64 uKey) const
    {
        tku::ReadLock lk(impl->m_mutex);
        unordered_map<r_uint64, tks::CETFDetailPtr>::iterator it = impl->m_etfDetails.find(uKey);
        return (it != impl->m_etfDetails.end()) ? it->second : tks::CETFDetailPtr();
    }

    tks::CETFDetailPtr CInstrumentCenter::getETFDetail(const string& strMarket, const string& strCode) const
    {
        r_uint64 uKey = tkq::stockHash(strMarket, strCode);
        return getETFDetail(uKey);
    }

    boost::shared_ptr<const unordered_map<r_uint64, tks::CETFDetailPtr> > CInstrumentCenter::getETFDetails() const
    {
        tku::ReadLock lk(impl->m_mutex);
        return boost::make_shared<const unordered_map<r_uint64, tks::CETFDetailPtr> >(impl->m_etfDetails);
    }

    // ── ETF 成分股 ────────────────────────────────────────────────────
    void CInstrumentCenter::setETFComponentsBatch(
        const unordered_map<r_uint64, vector<SETFComponentStock> >& allComponents)
    {
        tku::WriteLock lk(impl->m_mutex);
        for (const std::pair<const r_uint64, vector<SETFComponentStock> >& pair : allComponents)
        {
            impl->m_etfComponents[pair.first] = pair.second;
            for (const SETFComponentStock& cs : pair.second)
            {
                if (cs.strCode.empty())
                    continue;
                r_uint64 uStockKey = tkq::stockHash(cs.strMarket, cs.strCode);
                impl->m_stockToETFs[uStockKey].push_back(pair.first);
            }
        }
    }

    vector<CInstrumentCenter::SETFComponentStock> CInstrumentCenter::getETFComponents(r_uint64 uETFKey) const
    {
        tku::ReadLock lk(impl->m_mutex);
        unordered_map<r_uint64, vector<SETFComponentStock> >::const_iterator it = impl->m_etfComponents.find(uETFKey);
        if (it != impl->m_etfComponents.end())
            return it->second;
        return {};
    }

    boost::shared_ptr<const unordered_map<r_uint64, vector<CInstrumentCenter::SETFComponentStock> > >
    CInstrumentCenter::getAllETFComponents() const
    {
        tku::ReadLock lk(impl->m_mutex);
        return boost::make_shared<const unordered_map<r_uint64, vector<SETFComponentStock> > >(impl->m_etfComponents);
    }

    vector<r_uint64> CInstrumentCenter::getETFsByStock(r_uint64 uStockKey) const
    {
        tku::ReadLock lk(impl->m_mutex);
        unordered_map<r_uint64, vector<r_uint64> >::const_iterator it = impl->m_stockToETFs.find(uStockKey);
        if (it != impl->m_stockToETFs.end())
            return it->second;
        return {};
    }

    bool CInstrumentCenter::isETFComponent(r_uint64 uStockKey) const
    {
        tku::ReadLock lk(impl->m_mutex);
        return impl->m_stockToETFs.find(uStockKey) != impl->m_stockToETFs.end();
    }

    // ── 请求统计 ────────────────────────────────────────────────────
    void CInstrumentCenter::recordRequestStat(const string& strName, r_int32 nCount, r_int64 nTimeMs)
    {
        tku::WriteLock lk(impl->m_mutex);
        SRequestStat stat;
        stat.strName    = strName;
        stat.nCount     = nCount;
        stat.nTimeMs    = nTimeMs;
        stat.nTimestamp = static_cast<r_int64>(std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count());
        impl->m_requestStats.push_back(stat);
    }

    std::vector<SRequestStat> CInstrumentCenter::getRequestStats() const
    {
        tku::ReadLock lk(impl->m_mutex);
        return impl->m_requestStats;
    }

    r_int32 CInstrumentCenter::getInstrumentCount() const
    {
        tku::ReadLock lk(impl->m_mutex);
        return static_cast<r_int32>(impl->m_pInstruments->size());
    }

    r_int32 CInstrumentCenter::getETFCount() const
    {
        tku::ReadLock lk(impl->m_mutex);
        return static_cast<r_int32>(impl->m_etfDetails.size());
    }

    r_int32 CInstrumentCenter::getKLineCount() const
    {
        tku::ReadLock lk(impl->m_mutex);
        return static_cast<r_int32>(impl->m_klines.size());
    }

    r_int32 CInstrumentCenter::getKLineCount(r_uint64 uKey) const
    {
        tku::ReadLock lk(impl->m_mutex);
        unordered_map<r_uint64, map<r_int32, tks::CDailyKLinePtr> >::iterator it = impl->m_klines.find(uKey);
        return (it != impl->m_klines.end()) ? static_cast<r_int32>(it->second.size()) : 0;
    }

    r_int32 CInstrumentCenter::getTimeShareKLineCount() const
    {
        tku::ReadLock lk(impl->m_mutex);
        return static_cast<r_int32>(impl->m_timeShareKLines.size());
    }

}