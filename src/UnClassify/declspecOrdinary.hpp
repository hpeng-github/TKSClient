#ifndef __TKC_DECLSPECORDINARY_HPP__
#define __TKC_DECLSPECORDINARY_HPP__

/**
 *  __declspec(dllexport)：用于Windows中的动态库中，声明导出函数、类、对象等供外面调用，省略给出.def文件。即将函数、类等声明为导出函数，供其它程序调用，作为动态库的对外接口函数、类等。
 *                         .def文件(模块定义文件)是包含一个或多个描述各种DLL属性的Module语句的文本文件。.def文件或__declspec(dllexport)都是将公共符号导入到应用程序或从DLL导出函数。
 *                         如果不提供__declspec(dllexport)导出DLL函数，则DLL需要提供.def文件。
 *
 *  __declspec(dllimport): 用于Windows中，从别的动态库中声明导入函数、类、对象等供本动态库或exe文件使用。当你需要使用DLL中的函数时，往往不需要显示地导入函数，编译器可自动完成。
 *                         不使用__declspec(dllimport)也能正确编译代码，但使用__declspec(dllimport)使编译器可以生成更好的代码。编译器之所以能够生成更好的代码，是因为它可以确定函数是否存在于DLL中，
 *                         这使得编译器可以生成跳过间接寻址级别的代码，而这些代码通常会出现在跨DLL边界的函数调用中。声明一个导入函数，是说这个函数是从别的DLL导入。一般用于使用某个DLL的exe中。
**/

#ifdef TRANS_STATIC_ENV
    #define DLL_TRANS_ENV
#else
    #ifdef TRANS_EXPORT_ENV
        #define DLL_TRANS_ENV __declspec(dllexport)
    #else
        #define DLL_TRANS_ENV __declspec(dllimport)
    #endif
#endif

// bufferix
#ifdef TRANS_STATIC_DATACENTER
    #define DLL_TRANS_DATACENTER
#else
    #ifdef TRANS_EXPORT_DATACENTER
        #define DLL_TRANS_DATACENTER __declspec(dllexport)
    #else
        #define DLL_TRANS_DATACENTER __declspec(dllimport)
    #endif
#endif

// index
#ifdef TRANS_STATIC_INDEXKLINE
    #define DLL_TRANS_INDEXKLINE
#else
    #ifdef TRANS_EXPORT_INDEXKLINE
        #define DLL_TRANS_INDEXKLINE __declspec(dllexport)
    #else
        #define DLL_TRANS_INDEXKLINE __declspec(dllimport)
    #endif
#endif

#ifdef TRANS_STATIC_BASEPANEL
    #define DLL_TRANS_BASEPANEL
#else
    #ifdef TRANS_EXPORT_BASEPANEL
        #define DLL_TRANS_BASEPANEL __declspec(dllexport)
    #else
        #define DLL_TRANS_BASEPANEL __declspec(dllimport)
    #endif
#endif

#ifdef TRANS_STATIC_INDEXPANEL
    #define DLL_TRANS_INDEXPANEL
#else
    #ifdef TRANS_EXPORT_INDEXPANEL
        #define DLL_TRANS_INDEXPANEL __declspec(dllexport)
    #else
        #define DLL_TRANS_INDEXPANEL __declspec(dllimport)
    #endif
#endif

// quote
#ifdef TRANS_STATIC_QUOTEPANEL
    #define DLL_TRANS_QUOTEPANEL
#else
    #ifdef TRANS_EXPORT_QUOTEPANEL
        #define DLL_TRANS_QUOTEPANEL __declspec(dllexport)
    #else
        #define DLL_TRANS_QUOTEPANEL __declspec(dllimport)
    #endif
#endif

// tools
#ifdef TRANS_STATIC_TOOLSPANEL
    #define DLL_TRANS_TOOLSPANEL
#else
    #ifdef TRANS_EXPORT_TOOLSPANEL
        #define DLL_TRANS_TOOLSPANEL __declspec(dllexport)
    #else
        #define DLL_TRANS_TOOLSPANEL __declspec(dllimport)
    #endif
#endif

// setting
#ifdef TRANS_STATIC_SETTINGPANEL
    #define DLL_TRANS_SETTINGPANEL
#else
    #ifdef TRANS_EXPORT_SETTINGPANEL
        #define DLL_TRANS_SETTINGPANEL __declspec(dllexport)
    #else
        #define DLL_TRANS_SETTINGPANEL __declspec(dllimport)
    #endif
#endif

// profile
#ifdef TRANS_STATIC_PROFILEPANEL
    #define DLL_TRANS_PROFILEPANEL
#else
    #ifdef TRANS_EXPORT_PROFILEPANEL
        #define DLL_TRANS_PROFILEPANEL __declspec(dllexport)
    #else
        #define DLL_TRANS_PROFILEPANEL __declspec(dllimport)
    #endif
#endif

// home
#ifdef TRANS_STATIC_HOMEPANEL
    #define DLL_TRANS_HOMEPANEL
#else
    #ifdef TRANS_EXPORT_HOMEPANEL
        #define DLL_TRANS_HOMEPANEL __declspec(dllexport)
    #else
        #define DLL_TRANS_HOMEPANEL __declspec(dllimport)
    #endif
#endif

// strategy
#ifdef TRANS_STATIC_STRATEGYPANEL
    #define DLL_TRANS_STRATEGYPANEL
#else
    #ifdef TRANS_EXPORT_STRATEGYPANEL
        #define DLL_TRANS_STRATEGYPANEL __declspec(dllexport)
    #else
        #define DLL_TRANS_STRATEGYPANEL __declspec(dllimport)
    #endif
#endif

// ai panel
#ifdef TRANS_STATIC_AIPANEL
    #define DLL_TRANS_AIPANEL
#else
    #ifdef TRANS_EXPORT_AIPANEL
        #define DLL_TRANS_AIPANEL __declspec(dllexport)
    #else
        #define DLL_TRANS_AIPANEL __declspec(dllimport)
    #endif
#endif

// strategy engine
#ifdef TRANS_STATIC_STRATEGYENGINE
    #define DLL_TRANS_STRATEGYENGINE
#else
    #ifdef TRANS_EXPORT_STRATEGYENGINE
        #define DLL_TRANS_STRATEGYENGINE __declspec(dllexport)
    #else
        #define DLL_TRANS_STRATEGYENGINE __declspec(dllimport)
    #endif
#endif

// trade
#ifdef TRANS_STATIC_TRADEPANEL
    #define DLL_TRANS_TRADEPANEL
#else
    #ifdef TRANS_EXPORT_TRADEPANEL
        #define DLL_TRANS_TRADEPANEL __declspec(dllexport)
    #else
        #define DLL_TRANS_TRADEPANEL __declspec(dllimport)
    #endif
#endif

// statusbar
#ifdef TRANS_STATIC_STATUSBAR
    #define DLL_TRANS_STATUSBAR
#else
    #ifdef TRANS_EXPORT_STATUSBAR
        #define DLL_TRANS_STATUSBAR __declspec(dllexport)
    #else
        #define DLL_TRANS_STATUSBAR __declspec(dllimport)
    #endif
#endif

// ui
#ifdef TRANS_STATIC_UIMAIN
    #define DLL_TRANS_UIMAIN
#else
    #ifdef TRANS_EXPORT_UIMAIN
        #define DLL_TRANS_UIMAIN __declspec(dllexport)
    #else
        #define DLL_TRANS_UIMAIN __declspec(dllimport)
    #endif
#endif

#ifdef TRANS_STATIC_LOGINDIALOG
    #define DLL_TRANS_LOGINDIALOG
#else
    #ifdef TRANS_EXPORT_LOGINDIALOG
        #define DLL_TRANS_LOGINDIALOG __declspec(dllexport)
    #else
        #define DLL_TRANS_LOGINDIALOG __declspec(dllimport)
    #endif
#endif

// ClientManager
#ifdef TRANS_STATIC_CLIENTMANAGER
    #define DLL_TRANS_CLIENTMANAGER
#else
    #ifdef TRANS_EXPORT_CLIENTMANAGER
        #define DLL_TRANS_CLIENTMANAGER __declspec(dllexport)
    #else
        #define DLL_TRANS_CLIENTMANAGER __declspec(dllimport)
    #endif
#endif

// XtQuoteClient
#ifdef TRANS_STATIC_XTQUOTECLIENT
    #define DLL_TRANS_XTQUOTECLIENT
#else
    #ifdef TRANS_EXPORT_XTQUOTECLIENT
        #define DLL_TRANS_XTQUOTECLIENT __declspec(dllexport)
    #else
        #define DLL_TRANS_XTQUOTECLIENT __declspec(dllimport)
    #endif
#endif

// AiEngine
#ifdef TRANS_STATIC_AIENGINE
    #define DLL_TRANS_AIENGINE
#else
    #ifdef TRANS_EXPORT_AIENGINE
        #define DLL_TRANS_AIENGINE __declspec(dllexport)
    #else
        #define DLL_TRANS_AIENGINE __declspec(dllimport)
    #endif
#endif

// RiskControl
#ifdef TRANS_STATIC_RISKCONTROL
    #define DLL_TRANS_RISKCONTROL
#else
    #ifdef TRANS_EXPORT_RISKCONTROL
        #define DLL_TRANS_RISKCONTROL __declspec(dllexport)
    #else
        #define DLL_TRANS_RISKCONTROL __declspec(dllimport)
    #endif
#endif

#endif // __TKC_DECLSPECORDINARY_HPP__