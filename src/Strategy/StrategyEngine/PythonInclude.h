#ifndef __TKC_STRATEGY_STRATEGYENGINE_PYTHONINCLUDE_H__
#define __TKC_STRATEGY_STRATEGYENGINE_PYTHONINCLUDE_H__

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

#endif // __TKC_STRATEGY_STRATEGYENGINE_PYTHONINCLUDE_H__
