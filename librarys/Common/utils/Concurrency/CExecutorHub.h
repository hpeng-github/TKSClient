#ifndef __TKU_UTILS_CONCURRENCY_CEXECUTORHUB_H__
#define __TKU_UTILS_CONCURRENCY_CEXECUTORHUB_H__

#include <utils/UtilsCommon.h>
#include "declspec_3rd.hpp"
#include "CThreadPool.h"
#include <utils/Template/CAutoSingletonT.h>
#include <utils/Func/commonFunc.h>
#include <map>
#include <memory>
#include <string>
#include <future>
#include <type_traits>

namespace tku
{
    class CThreadPool;
    class CStrand;

    /// 线程池类型枚举（可扩展）
    enum EThreadPoolType
    {
        POOL_QUOTE     = 0,   // 行情数据处理
        POOL_TRADE     = 1,   // 交易处理
        POOL_DATA      = 2,   // 数据加载/缓存
        POOL_DATA_INIT = 3,   // 数据初始化（合约列表/交易日/ETF 拉取）
        POOL_NET       = 4,   // 网络 I/O（非 asio）
        POOL_GENERAL       = 5,   // 通用
        POOL_QUOTE_PARSE   = 6,   // 行情查询/订阅/解析
        POOL_AI            = 7,   // AI 请求/流式输出
        _POOL_COUNT,
    };

    TK_CLS_PTR_DECL(CExecutorHubPrivate);

    /// 线程池管理器：按枚举管理多个 CThreadPool，统一初始化/关闭。
    /// 使用方式：
    ///   CExecutorHub::instance()->init(configs);   // 启动时
    ///   CExecutorHub::instance()->submit(POOL_DATA, []{ ... });
    ///   std::shared_ptr<CStrand> strand = CExecutorHub::instance()->createStrand(POOL_QUOTE);
    class DLL_TRANS_UTILS CExecutorHub : public tku::CAutoSingletonT<CExecutorHub>
    {
        TK_CLS_IMPL_DECL(CExecutorHubPrivate, CExecutorHub)
    public:
        CExecutorHub();
        ~CExecutorHub();

        struct PoolConfig
        {
            std::size_t nThreadCount;     // 0 = hardware_concurrency
            PoolConfig() : nThreadCount(0) {}
        };

        /// 从枚举配置初始化所有线程池
        void init(const std::map<EThreadPoolType, PoolConfig>& configs);

        /// 从字符串名称配置初始化（"quote"/"trade"/"data"/"net"/"general"）
        void init(const std::map<std::string, PoolConfig>& configs);

        /// 停止所有线程池
        void shutdown();

        /// 按枚举获取线程池（未初始化返回 nullptr）
        CThreadPool* pool(EThreadPoolType eType);

        /// 便捷提交任务到指定池
        template<typename F>
        std::future<std::invoke_result_t<F> > submit(EThreadPoolType eType, F&& f)
        {
            return pool(eType)->submit(std::forward<F>(f));
        }

        /// 在指定池上创建 strand（串行执行器）
        std::shared_ptr<CStrand> createStrand(EThreadPoolType eType);
    };
}

#endif
