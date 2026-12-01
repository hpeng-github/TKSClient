/**
 *  stdafx.h：预编译头文件
 *  提前编译常用的头文件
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

#endif // __TK_STDAFX_3RD_H__
