/**
 *  stdafx.h — precompiled header for net library
 *
 *  @since  2026-11-16
 */
#ifndef __TKN_NET_STDAFX_H__
#define __TKN_NET_STDAFX_H__

// Shared PCH (force-included via vcxproj, but include for safety)
#include "stdafx_3rd.h"

// Boost.Asio
#include <boost/asio.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/strand.hpp>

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
#include <system_error>
#include <cstdint>
#include <cstddef>

#endif // __TKN_NET_STDAFX_H__
