#include "DataCenter.h"
#include "CInstrumentCenter.h"
#include <utils/Template/CAutoSingletonT.hpp>
#include <quoter/QuoteFunc.h>
#include <Quote/tks_QuoteStructs.h>
#include <filesystem>

IMPL_AUTOSINGLETONT(tkd::DataCenter);

namespace tkd
{
    static inline std::string trim(const std::string& s) {
        std::string::size_type start = s.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) return "";  // 全是空白
        std::string::size_type end = s.find_last_not_of(" \t\r\n");
        return s.substr(start, end - start + 1);
    }

    /************************************************************************/
    /* class DataCenterPrivate                                              */
    /************************************************************************/
    class DataCenterPrivate
    {
    public:
        DataCenterPrivate(DataCenter* _this)
            : impl(_this)
        {

        }

        DataCenter*                                         impl;
    };

    /************************************************************************/
    /* class DataCenter                                                     */
    /************************************************************************/
    DataCenter::DataCenter()
    {
        impl = boost::make_shared<DataCenterPrivate>(this);
    }

    DataCenter::~DataCenter()
    {

    }

    void DataCenter::init()
    {
        // 合约列表和交易日由 CXtQuoteClient::init() 从 XtServer 实时加载
        // 实时行情由 subscribeQuotes 推送更新

        {
            unordered_map<r_uint64, map<r_int32, tks::CDailyKLinePtr> > klines;

            std::filesystem::directory_iterator iter("E:/workspace/CppCode/TKS/_runtime/data/quote/k-line/");
            std::filesystem::directory_iterator end;
            for (; iter != end; ++iter)
            {
                const std::filesystem::directory_entry& entry = *iter;

                if (entry.is_regular_file() && entry.path().extension() == ".csv")
                {
                    std::ifstream file(entry.path());
                    std::string line;
                    bool firstLine = true;
                    while (std::getline(file, line)) {
                        if (firstLine) {
                            firstLine = false; // 跳过表头
                            continue;
                        }
                        std::stringstream ss(line);
                        std::string cell;
                        std::vector<std::string> fields;

                        while (std::getline(ss, cell, ',')) {
                            // 去掉首尾空格
                            cell = trim(cell);

                            // 去掉首尾双引号
                            if (cell.size() >= 2 && cell.front() == '"' && cell.back() == '"')
                            {
                                cell = cell.substr(1, cell.size() - 2);
                            }

                            fields.push_back(cell);
                        }

                        if (fields.size() < 3) {
                            // 字段不足，忽略
                            continue;
                        }

                        string strMarket = fields[0].substr(fields[0].find_last_of('.') + 1);;
                        string strCode = fields[0].substr(0, fields[0].find_last_of('.'));
                        r_int32 nTradeDate = atoi(fields[1].c_str());

                        tks::CDailyKLinePtr ptrKLine = boost::make_shared<tks::CDailyKLine>();
                        ptrKLine->m_dOpen = atof(fields[2].c_str());
                        ptrKLine->m_dColse = atof(fields[5].c_str());
                        ptrKLine->m_dLowest = atof(fields[4].c_str());
                        ptrKLine->m_dHighest = atof(fields[3].c_str());
                        ptrKLine->m_dVolume = atof(fields[9].c_str());
                        ptrKLine->m_dAmount = atof(fields[10].c_str());
                        klines[tkq::stockHash(strMarket, strCode)][nTradeDate] = ptrKLine;
                    }
                }
            }

            CInstrumentCenter::instance()->setKLineDatas(klines);
        }
    }

}