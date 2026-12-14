#ifndef __TKC_AI_AIENGINE_CAIDATASTREAM_H__
#define __TKC_AI_AIENGINE_CAIDATASTREAM_H__

#include <boost/function.hpp>

namespace tkc
{
    class CAiDataStream
    {
    public:
        CAiDataStream();
        ~CAiDataStream();

        void start();
        void stop();

        void setDataCallback(boost::function<void(const QString&)> fnCallback);
        void setFinishedCallback(boost::function<void()> fnCallback);

    private:
        bool                                    m_bRunning;
        boost::function<void(const QString&)>   m_fnDataCallback;
        boost::function<void()>                 m_fnFinishedCallback;
    };
}

#endif // __TKC_AI_AIENGINE_CAIDATASTREAM_H__
