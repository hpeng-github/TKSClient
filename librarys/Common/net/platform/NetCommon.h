/**
 *  NetCommon.h — net export macros, namespace, common macros
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_NETCOMMON_H__
#define __TKN_NET_NETCOMMON_H__

#include "declspec_3rd.hpp"

#ifndef _WIN32
    #undef  DLL_TRANS_NET
    #define DLL_TRANS_NET __attribute__((visibility("default")))
#endif

namespace tkn {} // TK Net namespace

#endif // __TKN_NET_NETCOMMON_H__
