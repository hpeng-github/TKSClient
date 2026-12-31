#ifndef __TKC_AI_AIENGINE_AIENGINECOMMON_H__
#define __TKC_AI_AIENGINE_AIENGINECOMMON_H__

#ifdef TRANS_STATIC_AIENGINE
    #define DLL_TRANS_AIENGINE
#else
    #ifdef TRANS_EXPORT_AIENGINE
        #define DLL_TRANS_AIENGINE __declspec(dllexport)
    #else
        #define DLL_TRANS_AIENGINE __declspec(dllimport)
    #endif
#endif

#endif // __TKC_AI_AIENGINE_AIENGINECOMMON_H__
