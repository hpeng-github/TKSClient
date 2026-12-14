#ifndef __TKC_STRATEGYENGINE_CTksPythonModule_H__
#define __TKC_STRATEGYENGINE_CTksPythonModule_H__

#pragma once

namespace tkc
{
    class CTksPythonModule
    {
    public:
        static bool registerModule();
        // PyInit_tks is defined in the .cpp file, not exposed in header
        // to avoid Python.h dependency in consuming projects
    };
}

#endif // __TKC_STRATEGYENGINE_CTksPythonModule_H__
