/**
 *  stdafx_ui.h — UI 层预编译头
 *  包含 stdafx_3rd.h + Qt + utils_ui，供所有 UI 项目使用
 *  
 *  规则：
 *   - 非控件类（QtCore/QtGui/QtXml/QtQml/QtSvg + 布局/动作/快捷键等）放在 PCH
 *   - 控件类（QWidget/QLabel/QPushButton/QMessageBox 等）不放在 PCH，必须经过 tkb:: 封装类使用
**/

#ifndef __TK_STDAFX_UI_H__
#define __TK_STDAFX_UI_H__

// 底层库 PCH（boost + std + CTypes.h + utils/Func + QuoteMeta.h）
#include "stdafx_3rd.h"

// Qt 非控件模块（QtCore/QtGui/QtXml/QtQml/QtSvg/QtNetwork 覆盖了大部分非控件类）
#include <QtCore>
#include <QtGui>
#include <QtXml>
#include <QtQml>
#include <QtSvg>
#include <qglobal.h>
#include <QtCore/qregularexpression.h>

// QtWidgets 中仅保留非可视化类（布局/动作/快捷键/绘图等）
#include <QtWidgets/qapplication.h>
#include <QtWidgets/qaction.h>
#include <QtWidgets/qlayout.h>
#include <QtWidgets/qshortcut.h>
#include <QtWidgets/qstackedlayout.h>
#include <QtWidgets/qstylepainter.h>
#include <QtWidgets/qwidgetaction.h>

// UI 工具
#include <utils_ui/qstrings.h>
#include <utils_ui/QtHelper.h>

#endif // __TK_STDAFX_UI_H__
