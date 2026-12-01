/**
 *  stdafx.h：预编译头文件
 *  提前编译常用的头文件
**/

#ifndef __TK_ENV_STDAFX_H__
#define __TK_ENV_STDAFX_H__

#define WIN32_LEAN_AND_MEAN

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
#include <limits>
#include <mutex>

// fmt
#include <fmt/format.h>

// boost库
#include <boost/thread.hpp>
#include <boost/shared_ptr.hpp>
#include <boost/thread/recursive_mutex.hpp>
#include <boost/thread/shared_mutex.hpp>
#include <boost/bind.hpp>
#include <boost/algorithm/string.hpp>
#include <boost/format.hpp>
#include <boost/make_shared.hpp>
#include <boost/enable_shared_from_this.hpp>
#include <boost/property_tree/ptree.hpp>

// Qt（CPathProvider 需要）
#include <QString>
#include <QDir>
#include <QCoreApplication>

// 本地函数
#include <utils/Func/CTypes.h>
#include <utils/Func/CFlags.h>
#include <utils/Func/strings.h>
#include <utils/Func/commonID.h>
#include <utils/Func/commonDef.h>
#include <utils/Func/commonFunc.h>
#include <utils/Func/defaultValue.h>

#endif // __TK_ENV_STDAFX_H__
