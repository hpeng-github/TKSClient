/**
 *  stdafx.h：预编译头文件
 *  提前编译常用的头文件
**/

#ifndef __TK_STDAFX_UI_H__
#define __TK_STDAFX_UI_H__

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

// qt库
#include <QtCore>
#include <QtGui>
#include <QtXml>
#include <QtQml>
#include <QtSvg>
#include <qglobal.h>
#include <QtCore/qregularexpression.h>
#include <QtWidgets/qwidget.h>
#include <QtWidgets/qtableview.h>
#include <QtWidgets/qframe.h>
#include <QtWidgets/qapplication.h>
#include <QtWidgets/qaction.h>
#include <QtWidgets/qmainwindow.h>
#include <QtWidgets/qpushbutton.h>
#include <QtWidgets/qlineedit.h>
#include <QtWidgets/qdialog.h>
#include <QtWidgets/qcombobox.h>
#include <QtWidgets/qgroupbox.h>
#include <QtWidgets/qlayout.h>
#include <QtWidgets/qmenu.h>
#include <QtWidgets/qscrollbar.h>
#include <QtWidgets/qheaderview.h>
#include <QtWidgets/qprogressbar.h>
#include <QtWidgets/qradiobutton.h>
#include <QtWidgets/qcheckbox.h>
#include <QtWidgets/qspinbox.h>
#include <QtWidgets/qtextedit.h>
#include <QtWidgets/qtreewidget.h>
#include <QtWidgets/qprogressbar.h>
#include <QtWidgets/qlistview.h>
#include <QtWidgets/qmenubar.h>
#include <QtWidgets/qfiledialog.h>
#include <QtWidgets/qmessagebox.h>
#include <QtWidgets/qlabel.h>
#include <QtWidgets/qtablewidget.h>
#include <QtWidgets/qlistwidget.h>
#include <QtWidgets/qbuttongroup.h>
#include <QtWidgets/qdatetimeedit.h>
#include <QtWidgets/qtableview.h>
#include <QtWidgets/qdatetimeedit.h>
#include <QtWidgets/qtooltip.h>
#include <QtWidgets/qwidget.h>
#include <QtWidgets/qsplitter.h>
#include <QtWidgets/qscrollarea.h>
#include <QtWidgets/qtoolbutton.h>
#include <QtWidgets/qtoolbar.h>
#include <QtWidgets/qstylepainter.h>
#include <QtWidgets/qwidgetaction.h>
#include <QtWidgets/qcalendarwidget.h>
#include <QtWidgets/qstackedlayout.h>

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

// 本地函数
#include <utils/Func/CTypes.h>
#include <utils/Func/CFlags.h>
#include <utils/Func/commonID.h>
#include <utils/Func/commonDef.h>
#include <utils/Func/commonFunc.h>
#include <utils/Func/CMathex.h>

#include <quoter/QuoteMeta.h>

#include <utils_ui/qstrings.h>
#include <utils_ui/QtHelper.h>

#endif // __TK_STDAFX_UI_H__
