#ifndef __TKC_TRADE_RISKCONTROL_CRISKMONITOR_H__
#define __TKC_TRADE_RISKCONTROL_CRISKMONITOR_H__

#include "RiskControlDef.h"

#include <thread>

namespace tkc
{
    class CRiskEngine;

    class CRiskMonitor
    {
    public:
        explicit CRiskMonitor(CRiskEngine* pEngine);
        ~CRiskMonitor();

        void start(r_int32 nIntervalMs = 1000);
        void stop();
        bool isRunning() const;

    private:
        CRiskEngine*            m_pEngine;
        std::atomic<bool>       m_bRunning;
        r_int32                 m_nIntervalMs;
        std::thread             m_thread;
    };
}

#endif // __TKC_TRADE_RISKCONTROL_CRISKMONITOR_H__
