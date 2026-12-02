/**
 *  stdafx_3rd.h — 底层库预编译头
 *  包含 boost + std + CTypes.h + utils/Func，供所有底层库项目使用
**/

#ifndef __TK_STDAFX_3RD_H__
#define __TK_STDAFX_3RD_H__

#define WIN32_LEAN_AND_MEAN             // 从 Windows 头文件中排除极少使用的内容

using namespace std;

// 标准库
#include <stdio.h>
#include <string>
#include <vector>
#include <sstream>
#include <fstream>
#include <iostream>
#include <algorithm>
#include <set>
#include <math.h>

// C++20 标准库
#include <span>
#include <memory>
#include <thread>
#include <atomic>
#include <functional>
#include <string_view>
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

// fmt
#include <fmt/format.h>

// boost 库
#include <boost/thread.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/thread/recursive_mutex.hpp>
#include <boost/thread/shared_mutex.hpp>
#include <boost/bind.hpp>
#include <boost/algorithm/string.hpp>
#include <boost/format.hpp>
#include <boost/make_shared.hpp>
#include <boost/enable_shared_from_this.hpp>

// boost.Asio（net/net_xt 网络层使用）
#include <boost/asio.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/strand.hpp>

// 项目类型别名（必须在任何项目头文件之前）
#include <utils/Func/CTypes.h>

// 项目通用工具（依赖 boost，必须在 boost 之后）
#include <utils/Func/commonDef.h>
#include <utils/Func/commonFunc.h>
#include <utils/Func/defaultValue.h>
#include <utils/Func/CFlags.h>
#include <utils/Func/CMathex.h>
#include <utils/Func/strings.h>
#include <utils/Func/commonID.h>

// 行情元数据
#include <quoter/QuoteMeta.h>

#endif // __TK_STDAFX_3RD_H__
