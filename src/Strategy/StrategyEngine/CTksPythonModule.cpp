#include "stdafx.h"
#include "CTksPythonModule.h"

namespace tkc
{
    static PyObject* py_tks_get_price(PyObject* /*self*/, PyObject* args);
    static PyObject* py_tks_get_kline(PyObject* /*self*/, PyObject* args);
    static PyObject* py_tks_log(PyObject* /*self*/, PyObject* args);
    static PyObject* py_tks_get_instruments(PyObject* /*self*/, PyObject* /*args*/);

    static PyMethodDef g_tksMethods[] = {
        {"get_price",       py_tks_get_price,       METH_VARARGS, "Get price data for a given instrument code"},
        {"get_kline",       py_tks_get_kline,       METH_VARARGS, "Get kline data for a given instrument code and period"},
        {"log",             py_tks_log,             METH_VARARGS, "Log a message via the C++ logging system"},
        {"get_instruments", py_tks_get_instruments, METH_NOARGS,  "Get list of available instrument codes"},
        {NULL,              NULL,                   0,            NULL}
    };

    static struct PyModuleDef g_tksModuleDef = {
        PyModuleDef_HEAD_INIT,
        "tks",
        "TKS strategy module — provides market data and logging to strategy scripts",
        -1,
        g_tksMethods,
        NULL,
        NULL,
        NULL,
        NULL
    };

    static PyObject* py_tks_get_price(PyObject* /*self*/, PyObject* args)
    {
        const char* code = NULL;
        if (!PyArg_ParseTuple(args, "s", &code))
        {
            return NULL;
        }
        return Py_BuildValue("");
    }

    static PyObject* py_tks_get_kline(PyObject* /*self*/, PyObject* args)
    {
        const char* code   = NULL;
        const char* period = NULL;
        if (!PyArg_ParseTuple(args, "ss", &code, &period))
        {
            return NULL;
        }
        PyObject* pList = PyList_New(0);
        return pList;
    }

    static PyObject* py_tks_log(PyObject* /*self*/, PyObject* args)
    {
        const char* msg = NULL;
        if (!PyArg_ParseTuple(args, "s", &msg))
        {
            return NULL;
        }
        if (msg != NULL)
        {
            LOGI_FUNC("[strategy] {}", msg);
        }
        Py_RETURN_NONE;
    }

    static PyObject* py_tks_get_instruments(PyObject* /*self*/, PyObject* /*args*/)
    {
        PyObject* pList = PyList_New(0);
        return pList;
    }

    // PyInit_tks — Python module init function (C linkage, not class member)
    PyMODINIT_FUNC PyInit_tks()
    {
        PyObject* pModule = PyModule_Create(&g_tksModuleDef);
        if (pModule == NULL)
        {
            LOGE_FUNC("failed to create tks module");
            return NULL;
        }
        LOGI_FUNC("tks module created");
        return pModule;
    }

    bool CTksPythonModule::registerModule()
    {
        r_int32 nResult = PyImport_AppendInittab("tks", PyInit_tks);
        if (nResult != 0)
        {
            LOGE_FUNC("PyImport_AppendInittab failed for 'tks'");
            return false;
        }
        LOGI_FUNC("'tks' module registered");
        return true;
    }
}
