/****************************************************************************
 *  @brief  ：客户端管理器 - 统一管理所有外部服务客户端（行情、交易等）
 *  @author  hxp
 *  @date   : 2026.11.15
 *  @notices：
 *     - 1.0：作为外部服务交互的入口管理器，管理 QuoteClient / TradeClient 等
 *     - 1.1：支持多家行情服务商 + 同一服务商下多模式行情源（迅投普通/集中）
 *           同时只激活一家服务商，但迅投激活时同时连接普通+集中两路（数据正交）
 *           配置持久化到 QSettings
 ****************************************************************************/

#ifndef __TKSC_CLIENTMANAGER_CCLIENTMANAGER_H__
#define __TKSC_CLIENTMANAGER_CCLIENTMANAGER_H__

#include <utils/Template/CAutoSingletonT.h>
#include <utils/Func/commonFunc.h>
#include <string>
#include <vector>
#include <functional>
#include <boost/signals2.hpp>
#include "QuoteSourceTypes.h"

namespace tksc
{
    // 消息分类
    enum EMessageCategory : r_int32
    {
        MSG_CAT_INIT   = 0,  // 初始化
        MSG_CAT_QUOTE  = 1,  // 行情
        MSG_CAT_TRADE  = 2,  // 交易
        MSG_CAT_SYSTEM = 3,  // 系统
    };

    // 前向声明
    class CXtQuoteClient;

    TK_CLS_PTR_DECL(CClientManagerPrivate);

    /// 客户端管理器
    /// 职责：统一管理所有与外部服务交互的客户端
    ///   - 行情客户端 (CXtQuoteClient) - 支持双路：普通 + 集中
    ///   - 交易客户端 (TODO: 未来扩展)
    ///
    /// 仅管理客户端生命周期 (连接/断开)，不负责数据初始化。
    /// 数据初始化由 CDataInitializer 独立编排。
    class DLL_TRANS_CLIENTMANAGER CClientManager : public tku::CAutoSingletonT<CClientManager>
    {
        TK_CLS_IMPL_DECL(CClientManagerPrivate, CClientManager)
    public:

        CClientManager();
        virtual ~CClientManager();

        /// 初始化所有客户端 (仅连接)
        /// 在 CBootstrap::initAfterLogin() 阶段4 中调用
        /// 前置条件：loadQuoteSourcesFromSettings() 已由 CBootstrap 在阶段3 之后调用
        void init();

        /// 关闭所有客户端
        void shutdown();

        /// 获取普通行情客户端（兼容旧接口）
        CXtQuoteClient* quoteClient();

        /// 获取普通行情客户端
        CXtQuoteClient* quoteClientNormal();

        /// 获取集中行情客户端
        CXtQuoteClient* quoteClientCentralized();

        /// 行情服务是否已连接（任一路连接成功即视为已连接）
        bool isQuoteConnected() const;
        bool isNormalQuoteConnected() const;
        bool isCentralizedQuoteConnected() const;

        /// 注册行情连接状态变化回调
        /// 任何连接/断开/登录状态变化都会触发此回调（可能在非UI线程调用）
        /// 若当前已连接/已登录, 注册时立即触发
        void onQuoteConnChanged(std::function<void()> slot);

        /// 状态消息通知 (进度/交易日切换等, 可在非UI线程调用)
        /// severity: 0=info, 1=warn, 2=error
        /// category: 0=初始化, 1=行情, 2=交易, 3=系统
        void notifyStatusMessage(const std::string& strText, r_int32 severity = 0, r_int32 category = 0);
        boost::signals2::connection onStatusMessage(std::function<void(const std::string&, r_int32, r_int32)> slot);

        /// 用当前配置重连行情服务（同时重连普通+集中两路）
        void reconnectQuote();

        /// 设置行情源配置 (init 前调用，兼容旧接口)
        void setQuoteConfig(const QuoteSourceConfig& config);

        /// 获取当前行情源配置（普通行情激活项的配置）
        const QuoteSourceConfig& quoteConfig() const;

        /// 设置多个行情源（持久化到内存，下次打开对话框时恢复）
        void setQuoteSources(const std::vector<QuoteSourceItem>& sources);

        /// 获取所有行情源
        const std::vector<QuoteSourceItem>& quoteSources() const;

        /// 当前激活的服务商索引
        r_int32 activeProvider() const;
        void setActiveProvider(r_int32 nProvider);

        /// 当前激活的普通行情源索引（-1 表示无）
        r_int32 activeNormalIndex() const;

        /// 设置激活的普通行情源索引（会同步更新 quoteConfig）
        void setActiveNormalIndex(r_int32 nIndex);

        /// 当前激活的集中行情源索引（-1 表示无）
        r_int32 activeCentralizedIndex() const;

        /// 设置激活的集中行情源索引
        void setActiveCentralizedIndex(r_int32 nIndex);

        /// 兼容旧接口：返回 activeNormalIndex
        r_int32 activeQuoteSourceIndex() const;

        /// 兼容旧接口：映射到 setActiveNormalIndex
        void setActiveQuoteSourceIndex(r_int32 nIndex);

        /// 从 QSettings 加载行情源配置
        void loadQuoteSourcesFromSettings();

        /// 保存行情源配置到 QSettings
        void saveQuoteSourcesToSettings();

        // ── 证券领域切换 ──
        tkq::ESecurityDomain getSecurityDomain() const;
        void setSecurityDomain(tkq::ESecurityDomain ESecurityDomain);
        boost::signals2::connection connectSecurityDomainChanged(std::function<void()> slot);

    private:
        /// 初始化行情客户端（双路）
        void _initQuoteClient();

        /// 按 subMode 从 m_quoteSources 取激活项配置连接指定客户端
        void _connectByMode(XunTouQuoteMode eMode, r_int32 nIndex);

        tkq::ESecurityDomain                 m_eSecurityDomain;
        boost::signals2::signal<void()> m_sigSecurityDomainChanged;
        boost::signals2::signal<void(const std::string&, r_int32, r_int32)> m_sigStatusMessage;
    };
}

#endif // __TKSC_CLIENTMANAGER_CCLIENTMANAGER_H__
