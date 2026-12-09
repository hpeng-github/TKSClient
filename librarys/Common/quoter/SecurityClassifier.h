/**
 *  SecurityClassifier.h — 证券分类器 (按市场+代码推断分类 ID)
 *
 *  基于 xtstocktype.lua 的代码前缀规则表, 将 (market, code) 映射为
 *  64 位 SecurityType 分类 ID.
 *
 *  规则来源: 201601_84th_sp1_release2_base/libs/base/src/common/xtstocktype.lua
 *  分类 ID 布局: 见 SecurityCategory.h
 *
 *  @author  hxp
 *  @since   2026-11-19
 */
#ifndef __TKQ_SECURITY_CLASSIFIER_H__
#define __TKQ_SECURITY_CLASSIFIER_H__

#include "SecurityCategory.h"
#include <string>

namespace tkq
{
    /// 按市场+代码计算 64 位分类 ID
    /// @param strMarket 市场 ("SH"/"SZ"/"BJ"/"HK"/期货市场代码/外盘代码)
    /// @param strCode   合约代码 (如 "600000"/"000001"/"510300"/"IF2312")
    /// @return TKSecuClass (高 32 位 = 分类, 低 32 位 = 0)
    DLL_TRANS_QUOTER TKSecuClass classify(const std::string& strMarket, const std::string& strCode);

    /// 判断合约是否匹配指定过滤条件
    /// @param id     classify() 返回的分类 ID
    /// @param filter 过滤 ID (非零字段才比较: MajorKind/Market/MinorKind)
    /// @return true 如果该合约匹配过滤条件
    DLL_TRANS_QUOTER bool matchCategory(TKSecuClass id, TKSecuClass filter);

    /// 获取分类中文名
    /// @param id 分类 ID
    /// @return 如 "沪A主板"/"创业板"/"ETF"/"债券"/"期货"/"期货期权"/"套利" 等
    DLL_TRANS_QUOTER const char* categoryName(TKSecuClass id);

    /// 期货品种索引 → 品种代码 (如 12 → "IF")
    /// @param varietyIndex DetailKind 字段的值
    /// @return 品种代码字符串, 未找到返回 nullptr
    DLL_TRANS_QUOTER const char* futureVarietyCode(r_uint64 varietyIndex);

    /// 从 categoryID 取品种代码 (同时匹配 market + varietyIndex, 避免跨交易所索引冲突)
    /// @param id 完整的 TKSecuClass (m_uSecurityID)
    /// @return 品种代码字符串, 未找到返回 nullptr
    DLL_TRANS_QUOTER const char* futureVarietyCodeById(TKSecuClass id);

} // namespace tkq

#endif // __TKQ_SECURITY_CLASSIFIER_H__
