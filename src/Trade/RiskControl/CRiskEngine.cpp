#include "CRiskEngine.h"
#include "CRiskEvaluator.h"

namespace tkc
{
    CRiskEngine::CRiskEngine()
        : m_pEvaluator(nullptr)
    {
    }

    CRiskEngine::~CRiskEngine()
    {
        shutdown();
    }

    bool CRiskEngine::initialize()
    {
        m_pEvaluator = new CRiskEvaluator();
        return true;
    }

    void CRiskEngine::shutdown()
    {
        if (m_pEvaluator)
        {
            delete m_pEvaluator;
            m_pEvaluator = nullptr;
        }
    }

    SRiskCheckResult CRiskEngine::checkBeforeOrder(const SRiskOrderCheck& sOrder)
    {
        std::lock_guard<std::mutex> lk(m_mtx);
        if (!m_pEvaluator)
        {
            SRiskCheckResult sResult;
            sResult.m_bPassed = true;
            sResult.m_nAction = RISK_ACTION_ALLOW;
            return sResult;
        }
        return m_pEvaluator->evaluateOrder(sOrder, m_sContext);
    }

    std::vector<SRiskCheckResult> CRiskEngine::checkPositions()
    {
        std::lock_guard<std::mutex> lk(m_mtx);
        if (!m_pEvaluator)
            return {};
        return m_pEvaluator->evaluatePositions(m_sContext);
    }

    void CRiskEngine::updateContext(const SRiskContext& sContext)
    {
        std::lock_guard<std::mutex> lk(m_mtx);
        m_sContext = sContext;
    }

    void CRiskEngine::addRule(IRiskRule* pRule)
    {
        std::lock_guard<std::mutex> lk(m_mtx);
        if (m_pEvaluator)
            m_pEvaluator->addRule(pRule);
    }

    void CRiskEngine::removeRule(const QString& qsRuleName)
    {
        std::lock_guard<std::mutex> lk(m_mtx);
        if (m_pEvaluator)
            m_pEvaluator->removeRule(qsRuleName);
    }

    std::vector<QString> CRiskEngine::getRuleNames() const
    {
        std::lock_guard<std::mutex> lk(m_mtx);
        if (!m_pEvaluator)
            return {};
        return m_pEvaluator->getRuleNames();
    }

    void CRiskEngine::setRiskCallback(
        boost::function<void(const SRiskCheckResult&)> fnCallback)
    {
        // TODO: store callback for async notifications
    }
}
