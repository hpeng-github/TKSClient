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
 *  2026-12-06 重构: 删除 DetailKind, 3 层有效层级,
 *    ETF/期货期权/套利提升为独立 MajorKind, 品种索引存入 MinorKind
 *
 *  @author  hxp
 *  @since   2026-11-19
 *  @refact  2026-12-06
 */

#include "SecurityClassifier.h"
#include <cstring>

namespace tkq
{
    using ST = SecurityType;

    // ── 整数前缀提取 ──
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

    // ── 期货品种索引表 (MinorKind, 按交易所 1-N) ──
    struct VarietyEntry
    {
        const char* code;
        r_uint64    market;
        r_uint64    index;
    };

    static const VarietyEntry s_varietyTable[] = {
        // CFFEX (1-11)
        {"IF",  ST::MARKET_CFFEX, 1},   {"IH",  ST::MARKET_CFFEX, 2},
        {"IC",  ST::MARKET_CFFEX, 3},   {"IM",  ST::MARKET_CFFEX, 4},
        {"T",   ST::MARKET_CFFEX, 5},   {"TF",  ST::MARKET_CFFEX, 6},
        {"TS",  ST::MARKET_CFFEX, 7},   {"TL",  ST::MARKET_CFFEX, 8},
        {"IO",  ST::MARKET_CFFEX, 9},   {"HO",  ST::MARKET_CFFEX, 10},
        {"MO",  ST::MARKET_CFFEX, 11},
        // SHFE (1-20)
        {"CU",  ST::MARKET_SHFE, 1},    {"AL",  ST::MARKET_SHFE, 2},
        {"ZN",  ST::MARKET_SHFE, 3},    {"PB",  ST::MARKET_SHFE, 4},
        {"NI",  ST::MARKET_SHFE, 5},    {"SN",  ST::MARKET_SHFE, 6},
        {"AU",  ST::MARKET_SHFE, 7},    {"AG",  ST::MARKET_SHFE, 8},
        {"RB",  ST::MARKET_SHFE, 9},    {"HC",  ST::MARKET_SHFE, 10},
        {"SS",  ST::MARKET_SHFE, 11},   {"FU",  ST::MARKET_SHFE, 12},
        {"BU",  ST::MARKET_SHFE, 13},   {"RU",  ST::MARKET_SHFE, 14},
        {"SP",  ST::MARKET_SHFE, 15},   {"AO",  ST::MARKET_SHFE, 16},
        {"BR",  ST::MARKET_SHFE, 17},   {"WR",  ST::MARKET_SHFE, 18},
        {"AD",  ST::MARKET_SHFE, 19},   {"OP",  ST::MARKET_SHFE, 20},
        // DCE (1-23)
        {"A",   ST::MARKET_DCE, 1},     {"M",   ST::MARKET_DCE, 2},
        {"Y",   ST::MARKET_DCE, 3},     {"P",   ST::MARKET_DCE, 4},
        {"C",   ST::MARKET_DCE, 5},     {"CS",  ST::MARKET_DCE, 6},
        {"JD",  ST::MARKET_DCE, 7},     {"L",   ST::MARKET_DCE, 8},
        {"V",   ST::MARKET_DCE, 9},     {"PP",  ST::MARKET_DCE, 10},
        {"J",   ST::MARKET_DCE, 11},    {"JM",  ST::MARKET_DCE, 12},
        {"I",   ST::MARKET_DCE, 13},    {"EG",  ST::MARKET_DCE, 14},
        {"EB",  ST::MARKET_DCE, 15},    {"PG",  ST::MARKET_DCE, 16},
        {"LH",  ST::MARKET_DCE, 17},    {"B",   ST::MARKET_DCE, 18},
        {"RR",  ST::MARKET_DCE, 19},    {"LG",  ST::MARKET_DCE, 20},
        {"FB",  ST::MARKET_DCE, 21},    {"BB",  ST::MARKET_DCE, 22},
        {"BZ",  ST::MARKET_DCE, 23},
        // CZCE (1-28)
        {"SR",  ST::MARKET_CZCE, 1},    {"CF",  ST::MARKET_CZCE, 2},
        {"TA",  ST::MARKET_CZCE, 3},    {"MA",  ST::MARKET_CZCE, 4},
        {"OI",  ST::MARKET_CZCE, 5},    {"RM",  ST::MARKET_CZCE, 6},
        {"SF",  ST::MARKET_CZCE, 7},    {"SM",  ST::MARKET_CZCE, 8},
        {"FG",  ST::MARKET_CZCE, 9},    {"AP",  ST::MARKET_CZCE, 10},
        {"CJ",  ST::MARKET_CZCE, 11},   {"UR",  ST::MARKET_CZCE, 12},
        {"SA",  ST::MARKET_CZCE, 13},   {"PF",  ST::MARKET_CZCE, 14},
        {"SH",  ST::MARKET_CZCE, 15},   {"CY",  ST::MARKET_CZCE, 16},
        {"PK",  ST::MARKET_CZCE, 17},   {"PX",  ST::MARKET_CZCE, 18},
        {"ZC",  ST::MARKET_CZCE, 19},   {"PM",  ST::MARKET_CZCE, 20},
        {"RI",  ST::MARKET_CZCE, 21},   {"PR",  ST::MARKET_CZCE, 22},
        {"WH",  ST::MARKET_CZCE, 23},   {"JR",  ST::MARKET_CZCE, 24},
        {"RS",  ST::MARKET_CZCE, 25},   {"SO",  ST::MARKET_CZCE, 26},
        {"PL",  ST::MARKET_CZCE, 27},   {"LR",  ST::MARKET_CZCE, 28},
        // INE (1-5)
        {"SC",  ST::MARKET_INE, 1},     {"LU",  ST::MARKET_INE, 2},
        {"BC",  ST::MARKET_INE, 3},     {"NR",  ST::MARKET_INE, 4},
        {"EC",  ST::MARKET_INE, 5},
        // GFEX (1-6)
        {"SI",  ST::MARKET_GFEX, 1},    {"LC",  ST::MARKET_GFEX, 2},
        {"PD",  ST::MARKET_GFEX, 3},    {"PT",  ST::MARKET_GFEX, 4},
        {"PS",  ST::MARKET_GFEX, 5},    {"LI",  ST::MARKET_GFEX, 6},
    };

    static const r_int32 s_varietyCount = sizeof(s_varietyTable) / sizeof(s_varietyTable[0]);

    // 从合约代码提取品种前缀 (字母部分)
    static std::string extractVarietyCode(const std::string& code)
    {
        size_t i = 0;
        while (i < code.size() && !isdigit((unsigned char)code[i]) &&
               code[i] != '&' && code[i] != ' ')
            ++i;
        return code.substr(0, i);
    }

    // 查找品种索引 (大小写不敏感)
    static r_uint64 lookupVarietyIndex(r_uint64 market, const std::string& varietyCode)
    {
        // 转大写
        std::string upperCode = varietyCode;
        for (size_t i = 0; i < upperCode.size(); ++i)
        {
            char& c = upperCode[i];
            if (c >= 'a' && c <= 'z') c -= 32;
        }
        for (r_int32 i = 0; i < s_varietyCount; ++i)
        {
            if (s_varietyTable[i].market == market &&
                upperCode == s_varietyTable[i].code)
                return s_varietyTable[i].index;
        }
        return 0;
    }

    // ── 沪市分类 ──
    static TKSecuClass classifySH(const std::string& code)
    {
        ST t;
        t.setMarket(ST::MARKET_SH);

        r_int32 n2 = p2(code);
        r_int32 n3 = p3(code);
        r_int32 n4 = p4(code);

        // ── 4 位前缀优先 ──

        // 可转债: 1000-1008, 1108-1114, 1180-1186
        if ((n4 >= 1000 && n4 <= 1008) ||
            (n4 >= 1108 && n4 <= 1114) ||
            (n4 >= 1180 && n4 <= 1186))
        {
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setMinorKind(ST::BOND_CONV);
            return t.value();
        }

        // REITs: 5080/5086/5087
        if (n4 == 5080 || n4 == 5086 || n4 == 5087)
        {
            t.setMajorKind(ST::MAJOR_KIND_REIT);
            return t.value();
        }

        // 封闭式基金: 5058
        if (n4 == 5058)
        {
            t.setMajorKind(ST::MAJOR_KIND_FUND);
            t.setMinorKind(ST::FUND_CEF);
            return t.value();
        }

        // 公司债/可交换债: 1220-1224, 1230-1234, 1370-1379, 1385-1389
        if ((n4 >= 1220 && n4 <= 1224) || (n4 >= 1230 && n4 <= 1234) ||
            (n4 >= 1370 && n4 <= 1379) || (n4 >= 1385 && n4 <= 1389))
        {
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setMinorKind(ST::BOND_CORP);
            return t.value();
        }

        // 企业债: 1225-1229
        if (n4 >= 1225 && n4 <= 1229)
        {
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setMinorKind(ST::BOND_ENT);
            return t.value();
        }

        // ETF: 5510-5519
        if (n4 >= 5510 && n4 <= 5519)
        {
            t.setMajorKind(ST::MAJOR_KIND_ETF);
            t.setMinorKind(ST::ETF_BOND);
            return t.value();
        }

        // ── 2 位前缀 ──

        // 沪A主板: 60****
        if (n2 == 60)
        {
            t.setMajorKind(ST::MAJOR_KIND_STOCK);
            t.setMinorKind(ST::STOCK_MAIN_A);
            return t.value();
        }

        // 沪B: 90****
        if (n2 == 90)
        {
            t.setMajorKind(ST::MAJOR_KIND_STOCK);
            t.setMinorKind(ST::STOCK_MAIN_B);
            return t.value();
        }

        // ── 3 位前缀 switch ──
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
            t.setMajorKind(ST::MAJOR_KIND_ETF);
            r_int32 n6 = code.size() >= 6
                ? n3 * 1000 + (code[3]-'0')*100 + (code[4]-'0')*10 + (code[5]-'0')
                : -1;
            if (n3 == 513 || n6 == 510900 ||
                (n3 == 520 && (n6 >= 520500 && n6 <= 520999)) || n3 == 526)
                t.setMinorKind(ST::ETF_CROSS_BORDER);
            else if (n6 == 511600 || n6 == 511700 || n6 == 511800 || n6 == 511900 || n6 == 519800)
                t.setMinorKind(ST::ETF_MONEY);
            else if (n6 == 518000 || n6 == 518800)
                t.setMinorKind(ST::ETF_GOLD);
            else if ((n6 >= 511000 && n6 <= 511500) || (n6 >= 551000 && n6 <= 551900))
                t.setMinorKind(ST::ETF_BOND);
            else if (n3 == 588 || n3 == 589)
                t.setMinorKind(ST::ETF_TECH);
            else
                t.setMinorKind(ST::ETF_SINGLE_SH);
            return t.value();
        }

        // ── 封闭式基金 ──
        case 500:
            t.setMajorKind(ST::MAJOR_KIND_FUND);
            t.setMinorKind(ST::FUND_CEF);
            return t.value();

        // ── LOF ──
        case 501: case 502: case 506:
            t.setMajorKind(ST::MAJOR_KIND_FUND);
            t.setMinorKind(ST::FUND_LOF);
            return t.value();

        // ── 科创板 ──
        case 688: case 689:
            t.setMajorKind(ST::MAJOR_KIND_STOCK);
            t.setMinorKind(ST::STOCK_STAR);
            return t.value();

        // ── 优先股 ──
        case 330:
            t.setMajorKind(ST::MAJOR_KIND_PREFERRED);
            return t.value();

        // ── 可转债 ──
        case 110: case 112: case 113:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setMinorKind(ST::BOND_CONV);
            return t.value();

        // ── 国债/地方债 ──
        case 9: case 10: case 19: case 20:
        case 101: case 109:
        case 130: case 140: case 147: case 157:
        case 160: case 171: case 173: case 186:
        case 198:
        case 230: case 231: case 232: case 233:
        case 234: case 235: case 236: case 237:
        case 238:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setMinorKind(ST::BOND_GOV);
            return t.value();

        // ── 公司债/可交换债 ──
        case 115: case 132: case 136: case 143:
        case 155: case 163: case 175: case 185: case 188:
        case 240: case 241: case 242: case 243:
        case 244: case 245: case 246: case 247:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setMinorKind(ST::BOND_CORP);
            return t.value();

        // ── 企业债 ──
        case 120: case 124: case 127: case 129: case 139:
        case 152: case 184: case 270: case 271: case 272:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setMinorKind(ST::BOND_ENT);
            return t.value();

        // ── 其它债券 ──
        case 18: case 28: case 38:
        case 121: case 125: case 126: case 128:
        case 135: case 145: case 150: case 151:
        case 162: case 166: case 167: case 177:
        case 178: case 194: case 196: case 197:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setMinorKind(ST::BOND_OTHER);
            return t.value();

        // ── 回购 ──
        case 201: case 202: case 203:
        case 204: case 205: case 206: case 207:
            t.setMajorKind(ST::MAJOR_KIND_REPO);
            return t.value();

        // ── 指数 ──
        case 0:
            t.setMajorKind(ST::MAJOR_KIND_INDEX);
            return t.value();

        default:
            break;
        }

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

        // ── 4 位前缀优先 ──

        // 政府支持债券: 1119
        if (n4 == 1119)
        {
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setMinorKind(ST::BOND_GOV);
            return t.value();
        }
        // 公司债: 1156-1159
        if (n4 >= 1156 && n4 <= 1159)
        {
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setMinorKind(ST::BOND_CORP);
            return t.value();
        }
        // 资产支持证券: 1191-1194
        if (n4 >= 1191 && n4 <= 1194)
        {
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setMinorKind(ST::BOND_ENT);
            return t.value();
        }
        // 可转债: 1210-1214
        if (n4 >= 1210 && n4 <= 1214)
        {
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setMinorKind(ST::BOND_CONV);
            return t.value();
        }
        // REITs: 1215-1219
        if (n4 >= 1215 && n4 <= 1219)
        {
            t.setMajorKind(ST::MAJOR_KIND_REIT);
            return t.value();
        }
        // 回购: 1318-1319
        if (n4 == 1318 || n4 == 1319)
        {
            t.setMajorKind(ST::MAJOR_KIND_REPO);
            return t.value();
        }

        // ── 2 位前缀: 创业板 30**** ──
        if (n2 == 30)
        {
            t.setMajorKind(ST::MAJOR_KIND_STOCK);
            t.setMinorKind(ST::STOCK_CHINEXT);
            return t.value();
        }

        // ── 3 位前缀 switch ──
        switch (n3)
        {
        // ── ETF ──
        case 158: case 159:
        {
            t.setMajorKind(ST::MAJOR_KIND_ETF);
            r_int32 n6 = code.size() >= 6
                ? n3 * 1000 + (code[3]-'0')*100 + (code[4]-'0')*10 + (code[5]-'0')
                : -1;
            if (n6 == 159980 || n6 == 159981 || n6 == 159985)
                t.setMinorKind(ST::ETF_FUTURE);
            else
                t.setMinorKind(ST::ETF_CROSS_MARKET);
            return t.value();
        }

        // ── 分级基金 (归入 LOF) ──
        case 150: case 151:
            t.setMajorKind(ST::MAJOR_KIND_FUND);
            t.setMinorKind(ST::FUND_LOF);
            return t.value();

        // ── 封闭式基金 ──
        case 184:
            t.setMajorKind(ST::MAJOR_KIND_FUND);
            t.setMinorKind(ST::FUND_CEF);
            return t.value();

        // ── 深A主板 ──
        case 0: case 1: case 2: case 3: case 4:
            t.setMajorKind(ST::MAJOR_KIND_STOCK);
            t.setMinorKind(ST::STOCK_SME);
            return t.value();

        // ── 国债/地方债 ──
        case 100: case 101: case 102: case 103:
        case 104: case 105: case 106: case 107:
        case 108: case 109: case 110: case 130:
        case 173:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setMinorKind(ST::BOND_GOV);
            return t.value();

        // ── 可转债 ──
        case 122: case 123: case 124: case 125:
        case 126: case 127: case 128: case 129:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setMinorKind(ST::BOND_CONV);
            return t.value();

        // ── 公司债 ──
        case 112: case 114: case 117: case 118: case 120:
        case 133: case 134: case 148: case 149:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setMinorKind(ST::BOND_CORP);
            return t.value();

        // ── 企业债/分离债/ABS ──
        case 111: case 115: case 116:
        case 135: case 136: case 137: case 138: case 139:
        case 143: case 144: case 146:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setMinorKind(ST::BOND_ENT);
            return t.value();

        // ── 优先股 ──
        case 140:
            t.setMajorKind(ST::MAJOR_KIND_PREFERRED);
            return t.value();

        // ── REITs ──
        case 180: case 181:
            t.setMajorKind(ST::MAJOR_KIND_REIT);
            return t.value();

        default:
            break;
        }

        // ── 2 位前缀 ──
        switch (n2)
        {
        // 地方政府债
        case 19: case 56: case 57: case 58: case 59:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setMinorKind(ST::BOND_GOV);
            return t.value();

        // ABS
        case 50: case 51:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setMinorKind(ST::BOND_ENT);
            return t.value();

        // 公司债
        case 52:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setMinorKind(ST::BOND_CORP);
            return t.value();

        // LOF
        case 16:
            t.setMajorKind(ST::MAJOR_KIND_FUND);
            t.setMinorKind(ST::FUND_LOF);
            return t.value();

        // 深B
        case 20:
            t.setMajorKind(ST::MAJOR_KIND_STOCK);
            t.setMinorKind(ST::STOCK_MAIN_B);
            return t.value();

        // 指数
        case 39:
            t.setMajorKind(ST::MAJOR_KIND_INDEX);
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
        // 国债
        case 802: case 812:
        case 801: case 809:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setMinorKind(ST::BOND_GOV);
            return t.value();

        // 公司债
        case 821:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setMinorKind(ST::BOND_CORP);
            return t.value();

        // 定向可转债
        case 810:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setMinorKind(ST::BOND_CONV);
            return t.value();

        // 非公开发行公司债
        case 910:
            t.setMajorKind(ST::MAJOR_KIND_BOND);
            t.setMinorKind(ST::BOND_OTHER);
            return t.value();

        // 指数
        case 899:
            t.setMajorKind(ST::MAJOR_KIND_INDEX);
            return t.value();

        // ETF
        case 950: case 951: case 952: case 953:
        case 954: case 955: case 956: case 957:
        case 958: case 959:
            t.setMajorKind(ST::MAJOR_KIND_ETF);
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
            t.setMinorKind(ST::STOCK_BSE);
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

        // 设置交易所
        r_uint64 eMarket = ST::MARKET_NONE;
        if (market == "CFFEX" || market == "IF" || market == "IFO" || market == "ZHONGJIN")
            eMarket = ST::MARKET_CFFEX;
        else if (market == "SHFE" || market == "SF" || market == "SFO" || market == "SHANGQI")
            eMarket = ST::MARKET_SHFE;
        else if (market == "DCE" || market == "DF" || market == "DFO" || market == "DASHANG")
            eMarket = ST::MARKET_DCE;
        else if (market == "CZCE" || market == "ZF" || market == "ZFO" || market == "ZHENGSHANG")
            eMarket = ST::MARKET_CZCE;
        else if (market == "INE" || market == "NENGYUAN")
            eMarket = ST::MARKET_INE;
        else if (market == "GFEX" || market == "GF" || market == "GFO" || market == "GUANGQI")
            eMarket = ST::MARKET_GFEX;

        t.setMarket(eMarket);
        t.setMajorKind(ST::MAJOR_KIND_FUTURE);

        // 套利合约检测 (大小写不敏感): 前缀 IPS/SPD/SPC, 或含 &/空格
        bool bIsSpread = false;
        if (code.size() >= 3)
        {
            char c0 = code[0], c1 = code[1], c2 = code[2];
            if (c0 >= 'a' && c0 <= 'z') c0 -= 32;
            if (c1 >= 'a' && c1 <= 'z') c1 -= 32;
            if (c2 >= 'a' && c2 <= 'z') c2 -= 32;
            if ((c0 == 'I' && c1 == 'P' && c2 == 'S') ||
                (c0 == 'S' && c1 == 'P' && (c2 == 'D' || c2 == 'C')))
                bIsSpread = true;
        }
        if (!bIsSpread)
        {
            for (size_t i = 0; i < code.size(); ++i)
            {
                if (code[i] == '&' || code[i] == ' ')
                {
                    bIsSpread = true;
                    break;
                }
            }
        }

        if (bIsSpread)
        {
            t.setMajorKind(ST::MAJOR_KIND_FUTURE_SPREAD);
            return t.value();
        }

        // MajorKind 由品种代码决定 (reclassifySpreadByVariety), 此处设默认值 FUTURE
        // 品种索引查找 (存入 MinorKind)
        std::string varietyCode = extractVarietyCode(code);
        if (!varietyCode.empty() && eMarket != ST::MARKET_NONE)
        {
            r_uint64 nIdx = lookupVarietyIndex(eMarket, varietyCode);
            if (nIdx != 0)
                t.setMinorKind(nIdx);
        }

        return t.value();
    }

    // ── 港股分类 ──
    static TKSecuClass classifyHK(const std::string& code)
    {
        ST t;
        t.setMarket(ST::MARKET_HK);
        t.setMajorKind(ST::MAJOR_KIND_HK_STOCK);
        return t.value();
    }

    // ── 外盘分类 ──
    static TKSecuClass classifyForeign(const std::string& market, const std::string& code)
    {
        ST t;
        t.setMajorKind(ST::MAJOR_KIND_FOREIGN);

        if (market == "CME")        { t.setMinorKind(ST::FOREIGN_CME);    t.setMarket(ST::MARKET_CME); }
        else if (market == "COMEX") { t.setMinorKind(ST::FOREIGN_COMEX);  t.setMarket(ST::MARKET_COMEX); }
        else if (market == "CBOT")  { t.setMinorKind(ST::FOREIGN_CBOT);   t.setMarket(ST::MARKET_CBOT); }
        else if (market == "NYMEX") { t.setMinorKind(ST::FOREIGN_NYMEX);  t.setMarket(ST::MARKET_NYMEX); }
        else if (market == "ICE")   { t.setMinorKind(ST::FOREIGN_ICE);    t.setMarket(ST::MARKET_ICE); }
        else if (market == "LME")   { t.setMinorKind(ST::FOREIGN_LME);    t.setMarket(ST::MARKET_LME); }
        else if (market == "SGX")   { t.setMinorKind(ST::FOREIGN_SGX);    t.setMarket(ST::MARKET_SGX); }
        else if (market == "EUREX") { t.setMinorKind(ST::FOREIGN_EUREX);  t.setMarket(ST::MARKET_EUREX); }
        else if (market == "ASX")   { t.setMinorKind(ST::FOREIGN_ASX);    t.setMarket(ST::MARKET_ASX); }
        else if (market == "HKFE")  { t.setMinorKind(ST::FOREIGN_HKFE);   t.setMarket(ST::MARKET_HKFE); }
        else if (market == "LIFFE") { t.setMinorKind(ST::FOREIGN_LIFFE);  t.setMarket(ST::MARKET_LIFFE); }
        else if (market == "MX")    { t.setMinorKind(ST::FOREIGN_MX);     t.setMarket(ST::MARKET_MX); }
        else if (market == "OSE")   { t.setMinorKind(ST::FOREIGN_OSE);    t.setMarket(ST::MARKET_OSE); }
        else if (market == "LPPM")  { t.setMinorKind(ST::FOREIGN_LPPM); }
        else if (market == "LBMA")  { t.setMinorKind(ST::FOREIGN_LBMA); }
        else if (market == "NYB")   { t.setMinorKind(ST::FOREIGN_NYB); }
        else if (market == "CBF")   { t.setMinorKind(ST::FOREIGN_CBF); }
        else                        t.setMinorKind(ST::MINOR_UNDEFINED);

        return t.value();
    }

    // ── 主入口 ──
    TKSecuClass classify(const std::string& strMarket, const std::string& strCode)
    {
        if (strCode.empty())
            return 0;

        if (strMarket == "SH" || strMarket == "sh")
            return classifySH(strCode);
        if (strMarket == "SZ" || strMarket == "sz")
            return classifySZ(strCode);
        if (strMarket == "BJ" || strMarket == "bj")
            return classifyBJ(strCode);

        if (strMarket == "HK" || strMarket == "hk")
            return classifyHK(strCode);

        if (strMarket == "CFFEX" || strMarket == "SHFE" || strMarket == "DCE" ||
            strMarket == "CZCE" || strMarket == "INE" || strMarket == "GFEX" ||
            strMarket == "IF" || strMarket == "SF" || strMarket == "DF" ||
            strMarket == "ZF" || strMarket == "GF" ||
            strMarket == "IFO" || strMarket == "SFO" || strMarket == "DFO" ||
            strMarket == "ZFO" || strMarket == "GFO" ||
            strMarket == "ZHONGJIN" || strMarket == "SHANGQI" ||
            strMarket == "DASHANG" || strMarket == "ZHENGSHANG" ||
            strMarket == "NENGYUAN" || strMarket == "GUANGQI")
            return classifyFuture(strMarket, strCode);

        if (strMarket == "CME" || strMarket == "COMEX" || strMarket == "CBOT" ||
            strMarket == "NYMEX" || strMarket == "ICE" || strMarket == "LME" ||
            strMarket == "SGX" || strMarket == "EUREX" || strMarket == "ASX" ||
            strMarket == "HKFE" || strMarket == "LIFFE" || strMarket == "MX" ||
            strMarket == "OSE" || strMarket == "LPPM" || strMarket == "LBMA" ||
            strMarket == "NYB" || strMarket == "CBF")
            return classifyForeign(strMarket, strCode);

        return 0;
    }

    bool matchCategory(TKSecuClass id, TKSecuClass filter)
    {
        if (filter == 0) return true;
        SecurityType t(id), f(filter);
        if (f.majorKind() != 0 && t.majorKind() != f.majorKind()) return false;
        if (f.market() != 0 && t.market() != f.market()) return false;
        if (f.minorKind() != 0 && t.minorKind() != f.minorKind()) return false;
        return true;
    }

    const char* categoryName(TKSecuClass id)
    {
        SecurityType t(id);
        switch (t.majorKind())
        {
        case ST::MAJOR_KIND_STOCK:
            switch (t.minorKind())
            {
            case ST::STOCK_MAIN_A:     return "沪A主板";
            case ST::STOCK_MAIN_B:     return "沪B";
            case ST::STOCK_SME:        return "中小板";
            case ST::STOCK_CHINEXT:    return "创业板";
            case ST::STOCK_STAR:       return "科创板";
            case ST::STOCK_BSE:        return "北交所";
            default:                          return "股票";
            }
        case ST::MAJOR_KIND_FUND:          return "基金";
        case ST::MAJOR_KIND_ETF:           return "ETF";
        case ST::MAJOR_KIND_BOND:          return "债券";
        case ST::MAJOR_KIND_INDEX:         return "指数";
        case ST::MAJOR_KIND_WARRANT:       return "权证";
        case ST::MAJOR_KIND_REPO:          return "回购";
        case ST::MAJOR_KIND_STOCK_OPTION:  return "股票期权";
        case ST::MAJOR_KIND_PREFERRED:     return "优先股";
        case ST::MAJOR_KIND_REIT:          return "REITs";
        case ST::MAJOR_KIND_FUTURE:        return "期货";
        case ST::MAJOR_KIND_FUTURE_OPTION: return "期货期权";
        case ST::MAJOR_KIND_FUTURE_SPREAD: return "套利";
        case ST::MAJOR_KIND_HK_STOCK:      return "港股";
        case ST::MAJOR_KIND_HK_FUND:       return "港股基金";
        case ST::MAJOR_KIND_HK_ETF:        return "港股ETF";
        case ST::MAJOR_KIND_FOREIGN:       return "外盘";
        default:                           return "未分类";
        }
    }

    const char* futureVarietyCode(r_uint64 varietyIndex)
    {
        for (r_int32 i = 0; i < s_varietyCount; ++i)
        {
            if (s_varietyTable[i].index == varietyIndex)
                return s_varietyTable[i].code;
        }
        return nullptr;
    }

    const char* futureVarietyCodeById(TKSecuClass id)
    {
        SecurityType t(id);
        r_uint64 market = t.market();
        r_uint64 varIdx = t.minorKind();
        for (r_int32 i = 0; i < s_varietyCount; ++i)
        {
            if (s_varietyTable[i].market == market && s_varietyTable[i].index == varIdx)
                return s_varietyTable[i].code;
        }
        return nullptr;
    }

} // namespace tkq
