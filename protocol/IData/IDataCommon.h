#ifndef __TK_PROTOCOL_IDATA_IDATACOMMON_H__
#define __TK_PROTOCOL_IDATA_IDATACOMMON_H__

#ifdef TRANS_STATIC_IDATA
    #define DLL_TRANS_IDATA
#else
    #ifdef TRANS_EXPORT_IDATA
        #define DLL_TRANS_IDATA __declspec(dllexport)
    #else
        #define DLL_TRANS_IDATA __declspec(dllimport)
    #endif
#endif

#ifdef TRANS_STATIC_TKS_QUOTE
    #define DLL_TRANS_TKS_QUOTE
#else
    #ifdef TRANS_EXPORT_TKS_QUOTE
        #define DLL_TRANS_TKS_QUOTE __declspec(dllexport)
    #else
        #define DLL_TRANS_TKS_QUOTE __declspec(dllimport)
    #endif
#endif

#endif // __TK_PROTOCOL_IDATA_IDATACOMMON_H__
