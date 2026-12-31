#include "CAiDataStream.h"
#include <utils/Log/CLogCenter.h>

#include <utils/Concurrency/CExecutorHub.h>
#include <thread>
#include <chrono>

namespace tkc
{
    CAiDataStream::CAiDataStream()
        : m_bRunning(false)
    {
    }

    CAiDataStream::~CAiDataStream()
    {
        stop();
    }

    void CAiDataStream::setDataCallback(boost::function<void(const QString&)> fnCallback)
    {
        m_fnDataCallback = fnCallback;
    }

    void CAiDataStream::setFinishedCallback(boost::function<void()> fnCallback)
    {
        m_fnFinishedCallback = fnCallback;
    }

    void CAiDataStream::start()
    {
        if (m_bRunning)
            return;

        m_bRunning = true;

        tku::CExecutorHub::instance()->submit(tku::POOL_AI, [this]() {
            while (m_bRunning)
            {
                std::this_thread::sleep_for(std::chrono::seconds(1));
                if (!m_bRunning)
                    break;

                QString qsData = QStringLiteral("stream_tick_%1")
                    .arg(QDateTime::currentMSecsSinceEpoch());
                if (m_fnDataCallback)
                    m_fnDataCallback(qsData);
            }

            if (m_fnFinishedCallback)
                m_fnFinishedCallback();
        });

        LOGI("[AI] data stream started (interval=1000ms)");
    }

    void CAiDataStream::stop()
    {
        m_bRunning = false;
        LOGI("[AI] data stream stopped");
    }
}
