/****************************************************************************
 *  @brief  ：自选股管理器 (内存 + 文件持久化)
 *  @date   : 2026-11-19
 ****************************************************************************/

#ifndef __TKD_BUFFERIX_CWATCHLISTMANAGER_H__
#define __TKD_BUFFERIX_CWATCHLISTMANAGER_H__

#include <utils/Template/CAutoSingletonT.h>
#include <utils/Func/commonDef.h>
#include <Quote/tks_QuoteStructs_Def.h>
#include <functional>
#include <boost/signals2.hpp>
#include <vector>

namespace tkd
{
    class DLL_TRANS_DATACENTER CWatchlistManager : public tku::CAutoSingletonT<CWatchlistManager>
    {
    public:
        CWatchlistManager();
        virtual ~CWatchlistManager();

        void addStock(r_uint64 uKey);
        void removeStock(r_uint64 uKey);
        bool contains(r_uint64 uKey) const;
        std::vector<r_uint64> getWatchlist() const;
        void clear();

        /// 自选列表变更信号 (add/remove/clear 完成后触发)
        boost::signals2::connection connectChanged(std::function<void()> slot);

    private:
        void loadFromFile();
        void saveToFile() const;

        mutable tku::RWMutex                 m_mutex;
        std::vector<r_uint64>                m_keys;
        boost::signals2::signal<void()>      m_sigChanged;
    };
}

#endif // __TKD_BUFFERIX_CWATCHLISTMANAGER_H__
