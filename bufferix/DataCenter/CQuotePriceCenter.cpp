#include "CQuotePriceCenter.h"
#include "CInstrumentCenter.h"
#include <utils/Template/CAutoSingletonT.hpp>
#include <utils/Func/STLHelper.h>
#include <utils/Log/CLogCenter.h>
#include <utils/Concurrency/CExecutorHub.h>
#include <utils/Concurrency/CStrand.h>
#include <Quote/tks_QuoteStructs.h>
#include <quoter/SecurityClassifier.h>
#include <quoter/QuoteFunc.h>
#include <unordered_set>
#include <algorithm>

IMPL_AUTOSINGLETONT(tkd::CQuotePriceCenter);

namespace tkd
{
    /************************************************************************/
    /* class CQuotePriceCenterPrivate                                       */
    /************************************************************************/
    class CQuotePriceCenterPrivate
    {
    public:
        CQuotePriceCenterPrivate(CQuotePriceCenter* _this)
            : impl(_this)
        {
        }

        CQuotePriceCenter*                                      impl;

        // ── 价格存储 ──────────────────────────────────────────────
        tku::RWMutex                                            m_priceMutex;
        unordered_map<r_uint64, tks::CStockInstrumentPricePtr>       m_prices;

        // ── 期货价格存储 (独立于股票) ──────────────────────────────
        tku::RWMutex                                            m_futurePriceMutex;
        unordered_map<r_uint64, tks::CFutureInstrumentPricePtr> m_futurePrices;
        boost::signals2::signal<void(const vector<tks::CFutureInstrumentPricePtr>&)> m_sigFuturePriceChanged;

        // ── 订阅管理 ──────────────────────────────────────────────
        enum SubFilterType { ALL, CATEGORY, STOCK_LIST };

        struct Subscription
        {
            SubFilterType                                       filterType;
            tkq::TKSecuClass                                    categoryFilter = 0;
            unordered_set<r_uint64>                             stockKeySet;     // STOCK_LIST: 直接使用
            boost::signals2::signal<void(const vector<tks::CStockInstrumentPricePtr>&)> signal;
        };

        tku::RWMutex                                            m_subMutex;
        vector<boost::shared_ptr<Subscription> >                 m_subscriptions;

        // ── strand: 扇出异步化 + 批次合并 ────────────────────────
        tku::CStrandPtr                                        m_pPushStrand;
        unordered_map<r_uint64, tks::CStockInstrumentPricePtr>      m_pending;
        std::mutex                                             m_pendingMutex;

        // ── 期货 strand: 同上, 合并多次期货推送为一次扇出 ──────────
        tku::CStrandPtr                                        m_pFuturePushStrand;
        unordered_map<r_uint64, tks::CFutureInstrumentPricePtr> m_pendingFuture;
        std::mutex                                             m_pendingFutureMutex;

        /// 过滤变更价格, 返回匹配当前订阅的价格子集
        vector<tks::CStockInstrumentPricePtr> filterChangedPrices(
            const Subscription& sub,
            const unordered_map<r_uint64, tks::CStockInstrumentPricePtr>& changedPrices)
        {
            vector<tks::CStockInstrumentPricePtr> matched;
            if (sub.filterType == ALL)
            {
                matched.reserve(changedPrices.size());
                for (const std::pair<const r_uint64, tks::CStockInstrumentPricePtr>& pair : changedPrices)
                    matched.push_back(pair.second);
            }
            else if (sub.filterType == CATEGORY)
            {
                // 按 m_uSecurityID 过滤, 不走 keySet
                for (const std::pair<const r_uint64, tks::CStockInstrumentPricePtr>& pair : changedPrices)
                {
                    if (pair.second && tkq::matchCategory(pair.second->m_stock.m_uSecurityID, sub.categoryFilter))
                        matched.push_back(pair.second);
                }
            }
            else // STOCK_LIST: 查 stockKeySet
            {
                for (const std::pair<const r_uint64, tks::CStockInstrumentPricePtr>& pair : changedPrices)
                {
                    if (sub.stockKeySet.find(pair.first) != sub.stockKeySet.end())
                        matched.push_back(pair.second);
                }
            }
            return matched;
        }
    };


    /************************************************************************/
    /* class CQuotePriceCenter                                              */
    /************************************************************************/
    CQuotePriceCenter::CQuotePriceCenter()
    {
        impl = boost::make_shared<CQuotePriceCenterPrivate>(this);
        // 提前创建 strand (避免 updatePrices 多线程并发懒初始化竞争)
        impl->m_pPushStrand = tku::CExecutorHub::instance()->createStrand(tku::POOL_QUOTE);
        impl->m_pFuturePushStrand = tku::CExecutorHub::instance()->createStrand(tku::POOL_QUOTE);
    }

    CQuotePriceCenter::~CQuotePriceCenter()
    {
    }

    boost::signals2::connection CQuotePriceCenter::connectPriceChanged(
        std::function<void(const vector<tks::CStockInstrumentPricePtr>&)> slot)
    {
        boost::shared_ptr<CQuotePriceCenterPrivate::Subscription> pSub =
            boost::make_shared<CQuotePriceCenterPrivate::Subscription>();
        pSub->filterType = CQuotePriceCenterPrivate::ALL;
        boost::signals2::connection conn = pSub->signal.connect(slot);
        {
            tku::WriteLock lk(impl->m_subMutex);
            impl->m_subscriptions.push_back(pSub);
        }
        return conn;
    }

    boost::signals2::connection CQuotePriceCenter::connectPriceChanged(
        tkq::TKSecuClass categoryFilter,
        std::function<void(const vector<tks::CStockInstrumentPricePtr>&)> slot)
    {
        boost::shared_ptr<CQuotePriceCenterPrivate::Subscription> pSub =
            boost::make_shared<CQuotePriceCenterPrivate::Subscription>();
        pSub->filterType = CQuotePriceCenterPrivate::CATEGORY;
        pSub->categoryFilter = categoryFilter;
        LOGI("CQuotePriceCenter: subscribe CATEGORY filter=0x{:x}", (unsigned)categoryFilter);
        boost::signals2::connection conn = pSub->signal.connect(slot);
        {
            tku::WriteLock lk(impl->m_subMutex);
            impl->m_subscriptions.push_back(pSub);
        }
        return conn;
    }

    boost::signals2::connection CQuotePriceCenter::connectPriceChanged(
        const std::vector<r_uint64>& stockKeys,
        std::function<void(const vector<tks::CStockInstrumentPricePtr>&)> slot)
    {
        boost::shared_ptr<CQuotePriceCenterPrivate::Subscription> pSub =
            boost::make_shared<CQuotePriceCenterPrivate::Subscription>();
        pSub->filterType = CQuotePriceCenterPrivate::STOCK_LIST;
        pSub->stockKeySet = unordered_set<r_uint64>(stockKeys.begin(), stockKeys.end());
        boost::signals2::connection conn = pSub->signal.connect(slot);
        {
            tku::WriteLock lk(impl->m_subMutex);
            impl->m_subscriptions.push_back(pSub);
        }
        return conn;
    }

    void CQuotePriceCenter::updatePrices(const unordered_map<r_uint64, tks::CStockInstrumentPricePtr>& changedPrices)
    {
        if (changedPrices.empty())
            return;

        // 1. 合并到存储 (IO线程, fast)
        {
            tku::WriteLock lk(impl->m_priceMutex);
            for (const std::pair<const r_uint64, tks::CStockInstrumentPricePtr>& pair : changedPrices)
            {
                impl->m_prices[pair.first] = pair.second;
            }
        }

        // 2. 合并到 pending (IO线程, fast)
        {
            std::lock_guard<std::mutex> lk(impl->m_pendingMutex);
            for (const std::pair<const r_uint64, tks::CStockInstrumentPricePtr>& pair : changedPrices)
            {
                impl->m_pending[pair.first] = pair.second;
            }
        }

        // 3. post 扇出到 strand (异步, 合并多次推送为一次扇出)
        impl->m_pPushStrand->post([this]() {
            // swap pending 到本地
            unordered_map<r_uint64, tks::CStockInstrumentPricePtr> localPending;
            {
                std::lock_guard<std::mutex> lk(impl->m_pendingMutex);
                localPending.swap(impl->m_pending);
            }
            if (localPending.empty())
                return;

            // 复制订阅列表
            vector<boost::shared_ptr<CQuotePriceCenterPrivate::Subscription> > subscriptions;
            {
                tku::ReadLock lk(impl->m_subMutex);
                subscriptions = impl->m_subscriptions;
            }
            size_t nSubs = subscriptions.size();

            // 为 STOCK_LIST 订阅构建反向索引: key → [subscription indices]
            // 避免每个 STOCK_LIST 订阅遍历全部变更价格 (N×M → M×平均匹配数)
            unordered_map<r_uint64, vector<size_t>> reverseIndex;
            vector<size_t> allSubIndices;    // ALL 类型订阅索引
            vector<size_t> catSubIndices;    // CATEGORY 类型订阅索引
            bool bNeedCleanup = false;

            for (size_t i = 0; i < nSubs; ++i)
            {
                const boost::shared_ptr<CQuotePriceCenterPrivate::Subscription>& pSub = subscriptions[i];
                if (!pSub || pSub->signal.empty())
                {
                    if (pSub) bNeedCleanup = true;
                    continue;
                }
                switch (pSub->filterType)
                {
                case CQuotePriceCenterPrivate::ALL:
                    allSubIndices.push_back(i);
                    break;
                case CQuotePriceCenterPrivate::CATEGORY:
                    catSubIndices.push_back(i);
                    break;
                case CQuotePriceCenterPrivate::STOCK_LIST:
                    for (r_uint64 key : pSub->stockKeySet)
                        reverseIndex[key].push_back(i);
                    break;
                }
            }

            // 每个 STOCK_LIST / CATEGORY 订阅的批量结果
            vector<vector<tks::CStockInstrumentPricePtr>> batches(nSubs);

            // ALL 订阅共用全量列表 (signal 取 const ref, 无需复制多份)
            vector<tks::CStockInstrumentPricePtr> allPrices;
            allPrices.reserve(localPending.size());

            // 单次遍历全部变更价格
            for (const std::pair<const r_uint64, tks::CStockInstrumentPricePtr>& pair : localPending)
            {
                const tks::CStockInstrumentPricePtr& pPrice = pair.second;
                if (!pPrice)
                    continue;

                allPrices.push_back(pPrice);

                // CATEGORY: 按 m_uSecurityID 过滤 (仅遍历 CATEGORY 订阅, 非 全部订阅)
                for (size_t subIdx : catSubIndices)
                {
                    const auto& pSub = subscriptions[subIdx];
                    if (tkq::matchCategory(pPrice->m_stock.m_uSecurityID, pSub->categoryFilter))
                        batches[subIdx].push_back(pPrice);
                }

                // STOCK_LIST: 反向索引 O(1) 查找
                auto it = reverseIndex.find(pair.first);
                if (it != reverseIndex.end())
                {
                    for (size_t subIdx : it->second)
                        batches[subIdx].push_back(pPrice);
                }
            }

            // 分发
            for (size_t i = 0; i < nSubs; ++i)
            {
                const boost::shared_ptr<CQuotePriceCenterPrivate::Subscription>& pSub = subscriptions[i];
                if (!pSub || pSub->signal.empty())
                    continue;

                if (pSub->filterType == CQuotePriceCenterPrivate::ALL)
                {
                    if (!allPrices.empty())
                        pSub->signal(allPrices);
                }
                else if (!batches[i].empty())
                {
                    pSub->signal(batches[i]);
                }
            }

            // 延迟清理已断开的订阅
            if (bNeedCleanup)
            {
                tku::WriteLock lk(impl->m_subMutex);
                impl->m_subscriptions.erase(
                    std::remove_if(impl->m_subscriptions.begin(), impl->m_subscriptions.end(),
                        [](const boost::shared_ptr<CQuotePriceCenterPrivate::Subscription>& pSub) {
                            return !pSub || pSub->signal.empty();
                        }),
                    impl->m_subscriptions.end());
            }
        });
    }

    tks::CStockInstrumentPricePtr CQuotePriceCenter::getPrice(r_uint64 uKey) const
    {
        tku::ReadLock lk(impl->m_priceMutex);
        return tku::getMapValue(impl->m_prices, uKey, tks::CStockInstrumentPricePtr());
    }

    tks::CStockInstrumentPricePtr CQuotePriceCenter::getPrice(const std::string& strMarket, const std::string& strCode) const
    {
        r_uint64 uKey = tkq::stockHash(strMarket, strCode);
        tku::ReadLock lk(impl->m_priceMutex);
        return tku::getMapValue(impl->m_prices, uKey, tks::CStockInstrumentPricePtr());
    }

    r_int32 CQuotePriceCenter::getPriceCount() const
    {
        tku::ReadLock lk(impl->m_priceMutex);
        return static_cast<r_int32>(impl->m_prices.size());
    }

    void CQuotePriceCenter::clearAllPrices()
    {
        clearStockPrices();
        clearFuturePrices();
        LOGI("[PRICE] clearAllPrices: all stock + future prices cleared");
    }

    void CQuotePriceCenter::clearStockPrices()
    {
        tku::WriteLock lk(impl->m_priceMutex);
        impl->m_prices.clear();
        LOGI("[PRICE] clearStockPrices: stock prices cleared");
    }

    void CQuotePriceCenter::clearFuturePrices()
    {
        tku::WriteLock lk(impl->m_futurePriceMutex);
        impl->m_futurePrices.clear();
        LOGI("[PRICE] clearFuturePrices: future prices cleared");
    }

    // ── 期货价格存储 (独立于股票) ────────────────────────────────
    void CQuotePriceCenter::updateFuturePrices(const unordered_map<r_uint64, tks::CFutureInstrumentPricePtr>& changedPrices)
    {
        if (changedPrices.empty())
            return;

        // 1. 合并到存储 + 累积到 pending
        {
            tku::WriteLock lk(impl->m_futurePriceMutex);
            for (const std::pair<const r_uint64, tks::CFutureInstrumentPricePtr>& pair : changedPrices)
                impl->m_futurePrices[pair.first] = pair.second;
        }
        {
            std::lock_guard<std::mutex> lk(impl->m_pendingFutureMutex);
            for (const std::pair<const r_uint64, tks::CFutureInstrumentPricePtr>& pair : changedPrices)
                impl->m_pendingFuture[pair.first] = pair.second;
        }

        // 2. post 扇出到 strand (异步, 合并多次推送为一次扇出)
        impl->m_pFuturePushStrand->post([this]() {
            unordered_map<r_uint64, tks::CFutureInstrumentPricePtr> localPending;
            {
                std::lock_guard<std::mutex> lk(impl->m_pendingFutureMutex);
                localPending.swap(impl->m_pendingFuture);
            }
            if (localPending.empty())
                return;

            vector<tks::CFutureInstrumentPricePtr> changedVec;
            changedVec.reserve(localPending.size());
            for (const std::pair<const r_uint64, tks::CFutureInstrumentPricePtr>& pair : localPending)
                changedVec.push_back(pair.second);

            impl->m_sigFuturePriceChanged(changedVec);
        });
    }

    tks::CFutureInstrumentPricePtr CQuotePriceCenter::getFuturePrice(r_uint64 uKey) const
    {
        tku::ReadLock lk(impl->m_futurePriceMutex);
        unordered_map<r_uint64, tks::CFutureInstrumentPricePtr>::const_iterator it = impl->m_futurePrices.find(uKey);
        return (it != impl->m_futurePrices.end()) ? it->second : tks::CFutureInstrumentPricePtr();
    }

    tks::CFutureInstrumentPricePtr CQuotePriceCenter::getFuturePrice(const std::string& strMarket, const std::string& strCode) const
    {
        r_uint64 uKey = tkq::stockHash(strMarket, strCode);
        return getFuturePrice(uKey);
    }

    boost::signals2::connection CQuotePriceCenter::connectFuturePriceChanged(
        std::function<void(const std::vector<tks::CFutureInstrumentPricePtr>&)> slot)
    {
        return impl->m_sigFuturePriceChanged.connect(slot);
    }

    r_int32 CQuotePriceCenter::getFuturePriceCount() const
    {
        tku::ReadLock lk(impl->m_futurePriceMutex);
        return static_cast<r_int32>(impl->m_futurePrices.size());
    }
}
