#include "CConfigCenter.h"
#include <utils/Template/CAutoSingletonT.hpp>
#include <boost/property_tree/json_parser.hpp>
#include <boost/property_tree/ptree.hpp>
#include <sstream>

IMPL_AUTOSINGLETONT(tksc::CConfigCenter);

namespace tksc
{
    class CConfigCenterPrivate
    {
    public:
        CConfigCenterPrivate(CConfigCenter* _this) : impl(_this) {}

        CConfigCenter*   impl;
        std::string      m_strFilePath;
        CConfigCenter::LogConfig                                                  m_log;
        CConfigCenter::QuoteConfig                                                m_quote;
        CConfigCenter::TradeConfig                                                m_trade;
        std::map<std::string, tku::CExecutorHub::PoolConfig>                      m_threadPools;
    };

    static bool parsePtree(CConfigCenterPrivate* p, const boost::property_tree::ptree& pt)
    {
        try
        {
            p->m_log.strDir       = pt.get<std::string>("log.dir",           "logs");
            p->m_log.strLevel     = pt.get<std::string>("log.level",         "info");
            p->m_log.nMaxSizeMB   = pt.get<r_int32>("log.max_size_mb",           500);
            p->m_log.nMaxFiles    = pt.get<r_int32>("log.max_files",             10);

            p->m_quote.strHost            = pt.get<std::string>("quote.host",                  "127.0.0.1");
            p->m_quote.nPort              = pt.get<r_int32>("quote.port",                          9999);
            p->m_quote.nReconnectIntervalMs = pt.get<r_int32>("quote.reconnect_interval_ms",       3000);

            p->m_trade.strHost = pt.get<std::string>("trade.host", "127.0.0.1");
            p->m_trade.nPort   = pt.get<r_int32>("trade.port",         8888);

            p->m_threadPools.clear();
            boost::optional<const boost::property_tree::ptree&> opt = pt.get_child_optional("thread_pools");
            if (opt)
            {
                const boost::property_tree::ptree& poolsNode = opt.get();
                for (const boost::property_tree::ptree::value_type& item : poolsNode)
                {
                    const std::string& name = item.first;
                    const boost::property_tree::ptree& child = item.second;
                    tku::CExecutorHub::PoolConfig cfg;
                    cfg.nThreadCount = child.get<std::size_t>("threads", 0);
                    p->m_threadPools[name] = cfg;
                }
            }
            return true;
        }
        catch (const std::exception&)
        {
            return false;
        }
    }

    CConfigCenter::CConfigCenter()
    {
        impl = boost::make_shared<CConfigCenterPrivate>(this);
    }

    CConfigCenter::~CConfigCenter() {}

    bool CConfigCenter::load(const std::string& strFilePath)
    {
        impl->m_strFilePath = strFilePath;
        try
        {
            boost::property_tree::ptree pt;
            boost::property_tree::read_json(strFilePath, pt);
            return parsePtree(impl.get(), pt);
        }
        catch (const std::exception&)
        {
            return false;
        }
    }

    bool CConfigCenter::loadFromString(const std::string& strJson)
    {
        try
        {
            std::istringstream iss(strJson);
            boost::property_tree::ptree pt;
            boost::property_tree::read_json(iss, pt);
            return parsePtree(impl.get(), pt);
        }
        catch (const std::exception&)
        {
            return false;
        }
    }

    bool CConfigCenter::reload()
    {
        if (impl->m_strFilePath.empty())
            return false;
        return load(impl->m_strFilePath);
    }

    const CConfigCenter::LogConfig& CConfigCenter::log() const { return impl->m_log; }
    const CConfigCenter::QuoteConfig& CConfigCenter::quote() const { return impl->m_quote; }
    const CConfigCenter::TradeConfig& CConfigCenter::trade() const { return impl->m_trade; }
    const std::map<std::string, tku::CExecutorHub::PoolConfig>& CConfigCenter::threadPools() const { return impl->m_threadPools; }
}
