#include "CRiskMonitor.h"
#include "CRiskEngine.h"
#include <utils/Log/CLogCenter.h>

#include <chrono>

namespace tkc
{
    CRiskMonitor::CRiskMonitor(CRiskEngine* pEngine)
        : m_pEngine(pEngine)
        , m_bRunning(false)
        , m_nIntervalMs(1000)
    {
    }

    CRiskMonitor::~CRiskMonitor()
    {
        stop();
    }

    void CRiskMonitor::start(r_int32 nIntervalMs)
    {
        if (m_bRunning.load())
            return;

        m_nIntervalMs = nIntervalMs;
        m_bRunning.store(true);

        m_thread = std::thread([this]()
        {
            while (m_bRunning.load())
            {
                if (m_pEngine)
                {
                    std::vector<SRiskCheckResult> vResults = m_pEngine->checkPositions();
                    for (const SRiskCheckResult& sResult : vResults)
                    {
                        if (!sResult.m_bPassed)
                        {
                            spdlog::warn("[RiskMonitor] rule={} action={} reason={}",
                                sResult.m_qsRuleName.toStdString(),
                                sResult.m_nAction,
                                sResult.m_qsReason.toStdString());
                        }
                    }
                }

                // Sleep in small increments so stop() is responsive.
                std::chrono::steady_clock::time_point tEnd = std::chrono::steady_clock::now()
                          + std::chrono::milliseconds(m_nIntervalMs);
                while (m_bRunning.load() && std::chrono::steady_clock::now() < tEnd)
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(50));
                }
            }
        });
    }

    void CRiskMonitor::stop()
    {
        m_bRunning.store(false);
        if (m_thread.joinable())
            m_thread.join();
    }

    bool CRiskMonitor::isRunning() const
    {
        return m_bRunning.load();
    }
}
