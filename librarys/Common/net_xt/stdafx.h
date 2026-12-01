/**
 *  stdafx.h — precompiled header for net_xt library
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_XT_STDAFX_H__
#define __TKN_NET_XT_STDAFX_H__

// Shared PCH (force-included via vcxproj)
#include "stdafx_3rd.h"

// Boost.Asio
#include <boost/asio.hpp>
#include <boost/asio/steady_timer.hpp>

// Net library headers
#include "NetDefs.h"
#include "NetError.h"
#include "NetFactory.h"
#include "TcpSession.h"
#include "TcpServer.h"
#include "IProtocolHandler.h"
#include "IRpcDispatcher.h"
#include "IRpcFuture.h"
#include "IRpcSession.h"
#include "DecodedMessage.h"
#include "SessionConfig.h"

// C++20 standard library
#include <span>
#include <memory>
#include <thread>
#include <atomic>
#include <functional>
#include <string>
#include <string_view>
#include <vector>
#include <array>
#include <unordered_map>
#include <shared_mutex>
#include <mutex>
#include <chrono>
#include <optional>
#include <future>
#include <system_error>
#include <cstdint>
#include <cstddef>
#include <cstring>

#endif // __TKN_NET_XT_STDAFX_H__
