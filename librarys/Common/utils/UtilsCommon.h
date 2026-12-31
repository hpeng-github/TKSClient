#ifndef __TK_UTILS_UTILSCOMMON_H__
#define __TK_UTILS_UTILSCOMMON_H__

#ifdef TRANS_STATIC_UTILS
    #define DLL_TRANS_UTILS
#else
    #ifdef TRANS_EXPORT_UTILS
        #define DLL_TRANS_UTILS __declspec(dllexport)
    #else
        #define DLL_TRANS_UTILS __declspec(dllimport)
    #endif
#endif

#endif // __TK_UTILS_UTILSCOMMON_H__
