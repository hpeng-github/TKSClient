/**
 *  SecurityClassifier.cpp — 证券分类器实现
 *
 *  基于 xtstocktype.lua 代码前缀规则, 将 (market, code) 映射为 TKSecuClass.
 *  使用整数前缀匹配 (switch 跳转表, O(1)) 替代字符串遍历.
 *
 *  分类优先级 (避免歧义):
 *    ETF > 基金 > 债券 > 指数 > 股票
 *    (50 开头既可能是封基也可能是指数, 优先判 ETF/基金)
 *
 *  @author  hxp
 *  @since   2026-11-19
 */

#include "SecurityClassifier.h"
#include <cstring>

namespace tkq
{
    using ST = SecurityType;

    // ── 整数前缀提取 ──
    // 代码均为数字, 提取前 2/3/4 位为 r_int32, 供 switch 跳转表使用
    static inline r_int32 p2(const std::string& code)
    {
        if (code.size() < 2) return -1;
        return (code[0]-'0')*10 + (code[1]-'0');
    }

    static inline r_int32 p3(const std::string& code)
    {
        if (code.size() < 3) return -1;
        return (code[0]-'0')*100 + (code[1]-'0')*10 + (code[2]-'0');
    }

    static inline r_int32 p4(const std::string& code)
    {
        if (code.size() < 4) return -1;
        return (code[0]-'0')*1000 + (code[1]-'0')*100 + (code[2]-'0')*10 + (code[3]-'0');
    }

    // ── 沪市分类 ──
    static TKSecuClass classifySH(const std::string& code)
    {
        ST t;
        t.setMarket(ST::MARKET_SH);

        r_int32 n2 = p2(code);
        r_int32 n3 = p3(code);
        r_int32 n4 = p4(code);

        // ── 先检查需要 4 位精度的类型 (避免被 3 位规则误吞) ──

        // 可转债: 4位前缀须先于国债/地方债的 3 位判断
        // 1000-1008, 1108-1109, 1110-1114, 1180-1186
        if ((n4 >= 1000 && n4 <= 1008) ||
            (n4 >= 1108 && n4 <= 1114) ||
            (n4 >= 1180 && n4 <= 1186))
        {
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SH_MINOR_KIND_BOND_CCF);
            return t.value();
        }

        // REITs: 5080/5086/5087 须先于封基 500
        if (n4 == 5080 || n4 == 5086 || n4 == 5087)
        {
            t.setMajorKind(ST::MAJOR_KIND_REIT);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SH_MINOR_KIND_REITS_RET);
            return t.value();
        }

        // 封闭式基金: 5058 须先于 500
        if (n4 == 5058)
        {
            t.setMajorKind(ST::MAJOR_KIND_FUND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SH_MINOR_KIND_FUND_CEF);
            return t.value();
        }

        // 公司债/可交换债 4 位前缀: 1220-1224, 1230-1234, 1370-1374, 1375-1379, 1385-1389
        if ((n4 >= 1220 && n4 <= 1224) || (n4 >= 1230 && n4 <= 1234) ||
            (n4 >= 1370 && n4 <= 1379) || (n4 >= 1385 && n4 <= 1389))
        {
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SH_MINOR_KIND_BOND_CPF);
            return t.value();
        }

        // 企业债 4 位前缀: 1225-1229
        if (n4 >= 1225 && n4 <= 1229)
        {
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SH_MINOR_KIND_BOND_CBF);
            return t.value();
        }

        // ETF 4 位前缀: 5510-5519
        if (n4 >= 5510 && n4 <= 5519)
        {
            t.setMajorKind(ST::MAJOR_KIND_FUND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SH_MINOR_KIND_FUND_EBS);
            t.setDetailKind(ST::DETAIL_KIND_ETF_BOND);
            return t.value();
        }

        // ── 2 位前缀: 覆盖完整代码段 (先于 3 位 switch) ──

        // 沪A主板: 60**** (所有 60 开头)
        if (n2 == 60)
        {
            t.setMajorKind(ST::MAJOR_KIND_STOCK);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SH_MINOR_KIND_STOCK_ASH);
            return t.value();
        }

        // 沪B: 90**** (所有 90 开头)
        if (n2 == 90)
        {
            t.setMajorKind(ST::MAJOR_KIND_STOCK);
            t.setBoard(ST::BOARD_ZHU_BAN_B);
            t.setMinorKind(ST::SH_MINOR_KIND_STOCK_BSH);
            return t.value();
        }

        // ── 3 位前缀 switch (跳转表) ──
        switch (n3)
        {
        // ── ETF ──
        case 510: case 511: case 512: case 513:
        case 515: case 516: case 517: case 518:
        case 520: case 526: case 530:
        case 560: case 561: case 562: case 563:
        case 565: case 566: case 567:
        case 581: case 587: case 588: case 589:
        {
            t.setMajorKind(ST::MAJOR_KIND_FUND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SH_MINOR_KIND_FUND_EBS);
            // ETF 细分 (6 位完整代码前缀匹配)
            r_int32 n6 = code.size() >= 6
                ? n3 * 1000 + (code[3]-'0')*100 + (code[4]-'0')*10 + (code[5]-'0')
                : -1;
            if (n3 == 513 || n6 == 510900 ||
                (n3 == 520 && (n6 >= 520500 && n6 <= 520999)) || n3 == 526)
                t.setDetailKind(ST::DETAIL_KIND_ETF_CROSS_BORDER);
            else if (n6 == 511600 || n6 == 511700 || n6 == 511800 || n6 == 511900 || n6 == 519800)
                t.setDetailKind(ST::DETAIL_KIND_ETF_MONEY);
            else if (n6 == 518000 || n6 == 518800)
                t.setDetailKind(ST::DETAIL_KIND_ETF_GOLD);
            else if ((n6 >= 511000 && n6 <= 511500) || (n6 >= 551000 && n6 <= 551900))
                t.setDetailKind(ST::DETAIL_KIND_ETF_BOND);
            else if (n3 == 588 || n3 == 589)
                t.setDetailKind(ST::DETAIL_KIND_ETF_TECH);
            return t.value();
        }

        // ── 封闭式基金 ──
        case 500:
            t.setMajorKind(ST::MAJOR_KIND_FUND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SH_MINOR_KIND_FUND_CEF);
            return t.value();

        // ── LOF ──
        case 501: case 502: case 506:
            t.setMajorKind(ST::MAJOR_KIND_FUND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SH_MINOR_KIND_FUND_LOF);
            return t.value();

        // ── 科创板 ──
        case 688: case 689:
            t.setMajorKind(ST::MAJOR_KIND_STOCK);
            t.setBoard(ST::BOARD_KE_CHUANG_BAN);
            t.setMinorKind(ST::SH_MINOR_KIND_STOCK_KSH);
            return t.value();

        // ── 优先股 ──
        case 330:
            t.setMajorKind(ST::MAJOR_KIND_PREFERRED);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SH_MINOR_KIND_OPS);
            return t.value();

        // ── 可转债 (3 位前缀) ──
        case 110: case 112: case 113:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SH_MINOR_KIND_BOND_CCF);
            return t.value();

        // ── 国债/地方债 (GBF) ──
        case 9: case 10: case 19: case 20:    // 009/010/019/020 国债
        case 101: case 109:                   // 地方债
        case 130: case 140: case 147: case 157:
        case 160: case 171: case 173: case 186:
        case 198:
        case 230: case 231: case 232: case 233:
        case 234: case 235: case 236: case 237:
        case 238:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SH_MINOR_KIND_BOND_GBF);
            return t.value();

        // ── 公司债/可交换债 (CPF) ──
        case 115: case 132: case 136: case 143:
        case 155: case 163: case 175: case 185: case 188:
        case 240: case 241: case 242: case 243:
        case 244: case 245: case 246: case 247:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SH_MINOR_KIND_BOND_CPF);
            return t.value();

        // ── 企业债 (CBF) ──
        case 120: case 124: case 127: case 129: case 139:
        case 152: case 184: case 270: case 271: case 272:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SH_MINOR_KIND_BOND_CBF);
            return t.value();

        // ── 分离债/资产证券化/金融债/政策性金融债/私募债 (OBD) ──
        case 18: case 28: case 38:            // 018/028/038 金融债
        case 121: case 125: case 126: case 128:
        case 135: case 145: case 150: case 151:
        case 162: case 166: case 167: case 177:
        case 178: case 194: case 196: case 197:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SH_MINOR_KIND_BOND_OBD);
            return t.value();

        // ── 回购 ──
        case 201: case 202: case 203:         // 国债回购
        case 204:                             // 质押式回购
        case 205:                             // 报价回购
        case 206:                             // 协议回购
        case 207:                             // 三方回购
            t.setMajorKind(ST::MAJOR_KIND_REPO);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SH_MINOR_KIND_BOND_CRP);
            return t.value();

        // ── 指数 ──
        case 0:  // 000
            t.setMajorKind(ST::MAJOR_KIND_INDEX);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SH_MINOR_KIND_INDEX);
            return t.value();

        default:
            break;
        }

        // 未分类
        return 0;
    }

    // ── 深市分类 ──
    static TKSecuClass classifySZ(const std::string& code)
    {
        ST t;
        t.setMarket(ST::MARKET_SZ);

        r_int32 n2 = p2(code);
        r_int32 n3 = p3(code);
        r_int32 n4 = p4(code);

        // ── 先检查 4 位前缀 (更具体, 避免与 3 位冲突) ──

        // 政府支持债券: 1119 须先于企业债 111
        if (n4 == 1119)
        {
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SZ_MINOR_KIND_BOND_GOV);
            return t.value();
        }
        // 非公开发行公司债: 1156-1159 须先于分离债 115
        if (n4 >= 1156 && n4 <= 1159)
        {
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SZ_MINOR_KIND_BOND_CORP);
            return t.value();
        }
        // 资产支持证券: 1191-1194
        if (n4 >= 1191 && n4 <= 1194)
        {
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SZ_MINOR_KIND_BOND_ENT);
            return t.value();
        }
        // 可转债: 1210-1214
        if (n4 >= 1210 && n4 <= 1214)
        {
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SZ_MINOR_KIND_BOND_CONV);
            return t.value();
        }
        // REITs: 1215-1219
        if (n4 >= 1215 && n4 <= 1219)
        {
            t.setMajorKind(ST::MAJOR_KIND_REIT);
            t.setBoard(ST::BOARD_ZHONG_XIAO_BAN);
            t.setMinorKind(ST::SH_MINOR_KIND_REITS_RET);
            return t.value();
        }
        // 回购: 1318-1319
        if (n4 == 1318 || n4 == 1319)
        {
            t.setMajorKind(ST::MAJOR_KIND_REPO);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SZ_MINOR_KIND_BOND_GOV);
            return t.value();
        }

        // ── 2 位前缀: 创业板 30**** (所有 30 开头) ──
        if (n2 == 30)
        {
            t.setMajorKind(ST::MAJOR_KIND_STOCK);
            t.setBoard(ST::BOARD_CHUANG_YE_BAN);
            t.setMinorKind(ST::SZ_MINOR_KIND_STOCK_CYB);
            return t.value();
        }

        // ── 3 位前缀 switch ──
        switch (n3)
        {
        // ── ETF ──
        case 158: case 159:
        {
            t.setMajorKind(ST::MAJOR_KIND_FUND);
            t.setBoard(ST::BOARD_ZHONG_XIAO_BAN);
            t.setMinorKind(ST::SZ_MINOR_KIND_FUND_ETF);
            // ETF 细分 (6 位完整代码前缀匹配)
            r_int32 n6 = code.size() >= 6
                ? n3 * 1000 + (code[3]-'0')*100 + (code[4]-'0')*10 + (code[5]-'0')
                : -1;
            if (n6 == 159980 || n6 == 159981 || n6 == 159985)
                t.setDetailKind(ST::DETAIL_KIND_ETF_FUTURE);
            else
                t.setDetailKind(ST::DETAIL_KIND_ETF_CROSS_MARKET);
            return t.value();
        }

        // ── 分级基金 (归入 LOF) ──
        case 150: case 151:
            t.setMajorKind(ST::MAJOR_KIND_FUND);
            t.setBoard(ST::BOARD_ZHONG_XIAO_BAN);
            t.setMinorKind(ST::SZ_MINOR_KIND_FUND_LOF);
            return t.value();

        // ── 封闭式基金 ──
        case 184:
            t.setMajorKind(ST::MAJOR_KIND_FUND);
            t.setBoard(ST::BOARD_ZHONG_XIAO_BAN);
            t.setMinorKind(ST::SZ_MINOR_KIND_FUND_CEF);
            return t.value();

        // ── 深A主板 ──
        case 0: case 1: case 2: case 3: case 4:  // 000-004
            t.setMajorKind(ST::MAJOR_KIND_STOCK);
            t.setBoard(ST::BOARD_ZHONG_XIAO_BAN);
            t.setMinorKind(ST::SZ_MINOR_KIND_STOCK_ZA);
            return t.value();

        // ── 国债/地方债/政府支持债券 (GOV) ──
        case 100: case 101: case 102: case 103:
        case 104: case 105: case 106: case 107:
        case 108: case 109: case 110: case 130:
        case 173:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SZ_MINOR_KIND_BOND_GOV);
            return t.value();

        // ── 可转债 (CONV) ──
        case 122: case 123: case 124: case 125:
        case 126: case 127: case 128: case 129:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SZ_MINOR_KIND_BOND_CONV);
            return t.value();

        // ── 公司债/可交换债/非公开发行公司债 (CORP) ──
        case 112: case 114: case 117: case 118: case 120:
        case 133: case 134: case 148: case 149:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SZ_MINOR_KIND_BOND_CORP);
            return t.value();

        // ── 企业债/分离债/资产支持证券 (ENT) ──
        case 111: case 115: case 116:
        case 135: case 136: case 137: case 138: case 139:
        case 143: case 144: case 146:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SZ_MINOR_KIND_BOND_ENT);
            return t.value();

        // ── 非公开优先股 ──
        case 140:
            t.setMajorKind(ST::MAJOR_KIND_PREFERRED);
            t.setBoard(ST::BOARD_ZHONG_XIAO_BAN);
            t.setMinorKind(ST::SH_MINOR_KIND_OPS);
            return t.value();

        // ── REITs ──
        case 180: case 181:
            t.setMajorKind(ST::MAJOR_KIND_REIT);
            t.setBoard(ST::BOARD_ZHONG_XIAO_BAN);
            t.setMinorKind(ST::SH_MINOR_KIND_REITS_RET);
            return t.value();

        default:
            break;
        }

        // ── 2 位前缀 (地方政府债/LOF/深B/指数等) ──
        switch (n2)
        {
        // 地方政府债 (GOV)
        case 19: case 56: case 57: case 58: case 59:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SZ_MINOR_KIND_BOND_GOV);
            return t.value();

        // 资产支持证券 (ENT)
        case 50: case 51:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SZ_MINOR_KIND_BOND_ENT);
            return t.value();

        // 公司债 (CORP)
        case 52:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SZ_MINOR_KIND_BOND_CORP);
            return t.value();

        // LOF
        case 16:
            t.setMajorKind(ST::MAJOR_KIND_FUND);
            t.setBoard(ST::BOARD_ZHONG_XIAO_BAN);
            t.setMinorKind(ST::SZ_MINOR_KIND_FUND_LOF);
            return t.value();

        // 深B
        case 20:
            t.setMajorKind(ST::MAJOR_KIND_STOCK);
            t.setBoard(ST::BOARD_ZHU_BAN_B);
            t.setMinorKind(ST::SZ_MINOR_KIND_STOCK_B);
            return t.value();

        // 指数
        case 39:
            t.setMajorKind(ST::MAJOR_KIND_INDEX);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SZ_MINOR_KIND_INDEX);
            return t.value();

        default:
            break;
        }

        return 0;
    }

    // ── 北交所分类 ──
    static TKSecuClass classifyBJ(const std::string& code)
    {
        ST t;
        t.setMarket(ST::MARKET_BJ);

        r_int32 n3 = p3(code);

        switch (n3)
        {
        // 国债 (GBF)
        case 802: case 812:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SH_MINOR_KIND_BOND_GBF);
            return t.value();

        // 地方债 (GBF)
        case 801: case 809:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SH_MINOR_KIND_BOND_GBF);
            return t.value();

        // 公司债 (CPF)
        case 821:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SH_MINOR_KIND_BOND_CPF);
            return t.value();

        // 定向可转债 (CCF)
        case 810:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SH_MINOR_KIND_BOND_CCF);
            return t.value();

        // 非公开发行公司债 (OBD)
        case 910:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setBoard(ST::BOARD_ZHU_BAN_A);
            t.setMinorKind(ST::SH_MINOR_KIND_BOND_OBD);
            return t.value();

        // 指数
        case 899:
            t.setMajorKind(ST::MAJOR_KIND_INDEX);
            t.setBoard(ST::BOARD_BEI_JIAO);
            t.setMinorKind(ST::SH_MINOR_KIND_INDEX);
            return t.value();

        // ETF
        case 950: case 951: case 952: case 953:
        case 954: case 955: case 956: case 957:
        case 958: case 959:
            t.setMajorKind(ST::MAJOR_KIND_FUND);
            t.setBoard(ST::BOARD_BEI_JIAO);
            t.setMinorKind(ST::SH_MINOR_KIND_FUND_EBS);
            return t.value();

        // 股票
        case 430: case 431: case 432: case 433:
        case 434: case 435: case 436: case 437:
        case 438: case 439:
        case 830: case 831: case 832: case 833:
        case 834: case 835: case 836: case 837:
        case 838: case 839:
        case 870: case 871: case 872: case 873:
        case 874: case 875: case 876: case 877:
        case 878: case 879:
        case 920:
            t.setMajorKind(ST::MAJOR_KIND_STOCK);
            t.setBoard(ST::BOARD_BEI_JIAO);
            t.setMinorKind(ST::SH_MINOR_KIND_STOCK_ASH);
            return t.value();

        default:
            break;
        }

        return 0;
    }

    // ── 期货分类 ──
    static TKSecuClass classifyFuture(const std::string& market, const std::string& code)
    {
        ST t;
        t.setMajorKind(ST::MAJOR_KIND_FUTURE);

        // 按市场代码判断交易所 (同时设置 Market 和 MinorKind)
        if (market == "CFFEX" || market == "IF" || market == "ZHONGJIN") {
            t.setMinorKind(ST::FUTURE_MINOR_CFFEX);
            t.setMarket(ST::MARKET_CFFEX);
        } else if (market == "SHFE" || market == "SHANGQI") {
            t.setMinorKind(ST::FUTURE_MINOR_SHFE);
            t.setMarket(ST::MARKET_SHFE);
        } else if (market == "DCE" || market == "DASHANG") {
            t.setMinorKind(ST::FUTURE_MINOR_DCE);
            t.setMarket(ST::MARKET_DCE);
        } else if (market == "CZCE" || market == "ZHENGSHANG") {
            t.setMinorKind(ST::FUTURE_MINOR_CZCE);
            t.setMarket(ST::MARKET_CZCE);
        } else if (market == "INE" || market == "NENGYUAN") {
            t.setMinorKind(ST::FUTURE_MINOR_INE);
            t.setMarket(ST::MARKET_INE);
        } else if (market == "GFEX" || market == "GUANGQI") {
            t.setMinorKind(ST::FUTURE_MINOR_GF);
            t.setMarket(ST::MARKET_GFEX);
        } else {
            t.setMinorKind(ST::FUTURE_MINOR_UNDEFINED);
        }

        return t.value();
    }

    // ── 港股分类 ──
    static TKSecuClass classifyHK(const std::string& code)
    {
        ST t;
        t.setMarket(ST::MARKET_HK);
        t.setMajorKind(ST::MAJOR_KIND_HK_STOCK);
        t.setMinorKind(ST::HK_MINOR_KIND_STOCK);
        // 港股代码为数字, 无法通过前缀区分 ETF/指数
        // 后续可根据名称或服务端数据细分
        return t.value();
    }

    // ── 外盘分类 ──
    static TKSecuClass classifyForeign(const std::string& market, const std::string& code)
    {
        ST t;
        t.setMajorKind(ST::MAJOR_KIND_FOREIGN);

        // 按市场代码判断交易所 (同时设置 Market 和 MinorKind)
        if (market == "CME")        { t.setMinorKind(ST::FOREIGN_MINOR_CME);    t.setMarket(ST::MARKET_CME); }
        else if (market == "COMEX") { t.setMinorKind(ST::FOREIGN_MINOR_COMEX);  t.setMarket(ST::MARKET_COMEX); }
        else if (market == "CBOT")  { t.setMinorKind(ST::FOREIGN_MINOR_CBOT);   t.setMarket(ST::MARKET_CBOT); }
        else if (market == "NYMEX") { t.setMinorKind(ST::FOREIGN_MINOR_NYMEX);  t.setMarket(ST::MARKET_NYMEX); }
        else if (market == "ICE")   { t.setMinorKind(ST::FOREIGN_MINOR_ICE);    t.setMarket(ST::MARKET_ICE); }
        else if (market == "LME")   { t.setMinorKind(ST::FOREIGN_MINOR_LME);    t.setMarket(ST::MARKET_LME); }
        else if (market == "SGX")   { t.setMinorKind(ST::FOREIGN_MINOR_SGX);    t.setMarket(ST::MARKET_SGX); }
        else if (market == "EUREX") { t.setMinorKind(ST::FOREIGN_MINOR_EUREX);  t.setMarket(ST::MARKET_EUREX); }
        else if (market == "ASX")   { t.setMinorKind(ST::FOREIGN_MINOR_ASX);    t.setMarket(ST::MARKET_ASX); }
        else if (market == "HKFE")  { t.setMinorKind(ST::FOREIGN_MINOR_HKFE);   t.setMarket(ST::MARKET_HKFE); }
        else if (market == "LIFFE") { t.setMinorKind(ST::FOREIGN_MINOR_LIFFE);  t.setMarket(ST::MARKET_LIFFE); }
        else if (market == "MX")    { t.setMinorKind(ST::FOREIGN_MINOR_MX);     t.setMarket(ST::MARKET_MX); }
        else if (market == "OSE")   { t.setMinorKind(ST::FOREIGN_MINOR_OSE);    t.setMarket(ST::MARKET_OSE); }
        else if (market == "LPPM")  { t.setMinorKind(ST::FOREIGN_MINOR_LPPM); }
        else if (market == "LBMA")  { t.setMinorKind(ST::FOREIGN_MINOR_LBMA); }
        else if (market == "NYB")   { t.setMinorKind(ST::FOREIGN_MINOR_NYB); }
        else if (market == "CBF")   { t.setMinorKind(ST::FOREIGN_MINOR_CBF); }
        else                        t.setMinorKind(ST::FOREIGN_MINOR_UNDEFINED);

        return t.value();
    }

    // ── 主入口 ──
    TKSecuClass classify(const std::string& strMarket, const std::string& strCode)
    {
        if (strCode.empty())
            return 0;

        // 现货市场
        if (strMarket == "SH" || strMarket == "sh")
            return classifySH(strCode);
        if (strMarket == "SZ" || strMarket == "sz")
            return classifySZ(strCode);
        if (strMarket == "BJ" || strMarket == "bj")
            return classifyBJ(strCode);

        // 港股
        if (strMarket == "HK" || strMarket == "hk")
            return classifyHK(strCode);

        // 期货市场
        if (strMarket == "CFFEX" || strMarket == "SHFE" || strMarket == "DCE" ||
            strMarket == "CZCE" || strMarket == "INE" || strMarket == "GFEX" ||
            strMarket == "ZHONGJIN" || strMarket == "SHANGQI" ||
            strMarket == "DASHANG" || strMarket == "ZHENGSHANG" ||
            strMarket == "NENGYUAN" || strMarket == "GUANGQI")
            return classifyFuture(strMarket, strCode);

        // 外盘市场
        if (strMarket == "CME" || strMarket == "COMEX" || strMarket == "CBOT" ||
            strMarket == "NYMEX" || strMarket == "ICE" || strMarket == "LME" ||
            strMarket == "SGX" || strMarket == "EUREX" || strMarket == "ASX" ||
            strMarket == "HKFE" || strMarket == "LIFFE" || strMarket == "MX" ||
            strMarket == "OSE" || strMarket == "LPPM" || strMarket == "LBMA" ||
            strMarket == "NYB" || strMarket == "CBF")
            return classifyForeign(strMarket, strCode);

        // 未知市场
        return 0;
    }

    bool matchCategory(TKSecuClass id, TKSecuClass filter)
    {
        if (filter == 0) return true;
        SecurityType t(id), f(filter);
        // 非零字段才比较, 零表示该字段不过滤
        if (f.majorKind() != 0 && t.majorKind() != f.majorKind()) return false;
        if (f.market() != 0 && t.market() != f.market()) return false;
        if (f.board() != 0 && t.board() != f.board()) return false;
        return true;
    }

    const char* categoryName(TKSecuClass id)
    {
        SecurityType t(id);
        switch (t.majorKind())
        {
        case ST::MAJOR_KIND_STOCK:
            switch (t.board())
            {
            case ST::BOARD_ZHU_BAN_A:      return "沪A主板";
            case ST::BOARD_ZHU_BAN_B:      return "沪B";
            case ST::BOARD_ZHONG_XIAO_BAN: return "中小板";
            case ST::BOARD_CHUANG_YE_BAN:  return "创业板";
            case ST::BOARD_KE_CHUANG_BAN:  return "科创板";
            case ST::BOARD_BEI_JIAO:       return "北交所";
            default:                       return "股票";
            }
        case ST::MAJOR_KIND_FUND:
            if (isETF(id)) return "ETF";
            return "基金";
        case ST::MAJOR_KIND_BOND:    return "债券";
        case ST::MAJOR_KIND_INDEX:   return "指数";
        case ST::MAJOR_KIND_WARRANT: return "权证";
        case ST::MAJOR_KIND_REPO:    return "回购";
        case ST::MAJOR_KIND_OPTION:  return "期权";
        case ST::MAJOR_KIND_PREFERRED:return "优先股";
        case ST::MAJOR_KIND_REIT:    return "REITs";
        case ST::MAJOR_KIND_FUTURE:  return "期货";
        case ST::MAJOR_KIND_HK_STOCK:return "港股";
        case ST::MAJOR_KIND_HK_FUND: return "港股基金";
        case ST::MAJOR_KIND_FOREIGN: return "外盘";
        default:                     return "未分类";
        }
    }

} // namespace tkq
