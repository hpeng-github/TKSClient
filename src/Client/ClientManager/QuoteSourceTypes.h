/****************************************************************************
 *  @brief  ：行情源数据类型定义（独立于 CClientManager.h / CXtQuoteClient.h）
 *           抽取到独立头文件以避免 CXtQuoteClient <-> CClientManager 循环依赖。
 *  @author  hxp
 *  @date   : 2026.11.17
 ****************************************************************************/

#ifndef __TKSC_CLIENTMANAGER_QUOTESOURCETYPES_H__
#define __TKSC_CLIENTMANAGER_QUOTESOURCETYPES_H__

#include <string>

namespace tksc
{
    /// 行情源配置 (独立于 XtQuoteClient.h, 避免传递依赖)
    struct QuoteSourceConfig
    {
        std::string strHost;
        r_int32         nPort;
        std::string strProxyHost;
        r_int32         nProxyPort;
        std::string strUser;
        std::string strPassword;

        QuoteSourceConfig() : nPort(0), nProxyPort(0) {}
    };

    /// 行情源服务商类型
    enum QuoteProviderType
    {
        QP_XUNTOU = 0,     // 迅投
    };

    /// 迅投行情子模式
    enum XunTouQuoteMode
    {
        XTQM_NORMAL = 0,        // 普通行情
        XTQM_CENTRALIZED = 1,   // 集中行情
    };

    /// 行情源条目（一个完整可连接的配置项）
    struct QuoteSourceItem
    {
        QuoteProviderType   eProvider;     // 服务商
        r_int32                 nSubMode;      // 子模式（迅投：0=普通, 1=集中行情）
        std::string         strName;       // 显示名称
        QuoteSourceConfig   config;        // 连接配置

        QuoteSourceItem() : eProvider(QP_XUNTOU), nSubMode(XTQM_NORMAL) {}
    };

    /// 市场选择项 (状态栏行情设置中勾选市场)
    struct MarketSelectionItem
    {
        std::string strMarket;       // 市场代码: "SH"/"SZ"/"IF"/"SF"/"DF"/"ZF"/"INE"/"GF"/"IFO"/"SFO"/"DFO"/"SHO"/"SZO"
        std::string strDisplayName;  // 显示名称: "上海A股"/"中金所期货"/...
        bool        bSelected;       // 是否勾选
        bool        bInitialized;    // 是否已初始化
        bool        bIsFuture;       // 是否期货/期权市场 (false=股票)

        MarketSelectionItem() : bSelected(false), bInitialized(false), bIsFuture(false) {}
        MarketSelectionItem(const std::string& market, const std::string& name,
                           bool selected, bool initialized, bool isFuture)
            : strMarket(market), strDisplayName(name)
            , bSelected(selected), bInitialized(initialized), bIsFuture(isFuture) {}
    };
}

#endif // __TKSC_CLIENTMANAGER_QUOTESOURCETYPES_H__
