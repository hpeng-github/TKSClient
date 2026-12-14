#pragma once

#include <string>
#include <vector>
#include <memory>
#include <mutex>
#include <atomic>
#include <limits>

using namespace std;

#include <QtGui/qtguiglobal.h>
#include <QtCore/qstring.h>
#include <QtCore/qdir.h>
#include <QtCore/qfile.h>
#include <QtCore/qdatetime.h>
#include <QtCore/qjsondocument.h>
#include <QtCore/qjsonobject.h>
#include <QtCore/qjsonarray.h>

#include <spdlog/spdlog.h>

#include <boost/shared_ptr.hpp>
#include <boost/make_shared.hpp>

#include "declspec_3rd.hpp"

#include <utils/Func/CTypes.h>
#include <utils/Log/CLogCenter.h>

// Qt 定义了 slots 宏, 与 Python object.h 中的 slots 成员冲突
// 在包含 Python.h 之前取消 slots 宏定义
#undef slots

// Python embeddable 是 release 构建, Debug 模式下需要临时取消 _DEBUG
// 避免 Python.h 引用 debug-only 符号 (Py_NegativeRefcount 等)
#ifdef _DEBUG
  #define TKS_PYTHON_WAS_DEBUG
  #undef _DEBUG
#endif

#include <Python.h>

#ifdef TKS_PYTHON_WAS_DEBUG
  #define _DEBUG
  #undef TKS_PYTHON_WAS_DEBUG
#endif
