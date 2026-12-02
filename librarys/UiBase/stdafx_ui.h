/**
 *  stdafx_ui.h — UI 层预编译头
 *  包含 stdafx_3rd.h + Qt + utils_ui，供所有 UI 项目使用
**/

#ifndef __TK_STDAFX_UI_H__
#define __TK_STDAFX_UI_H__

// 底层库 PCH（boost + std + CTypes.h + utils/Func + QuoteMeta.h）
#include "stdafx_3rd.h"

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

// UI 工具
#include <utils_ui/qstrings.h>
#include <utils_ui/QtHelper.h>

#endif // __TK_STDAFX_UI_H__