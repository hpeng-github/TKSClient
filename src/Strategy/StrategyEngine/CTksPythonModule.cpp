#include "stdafx.h"
#include "CTksPythonModule.h"
#include <utils/Log/CLogCenter.h>

namespace tkc
{
    static PyObject* py_tks_get_price(PyObject* /*self*/, PyObject* args);
    static PyObject* py_tks_get_kline(PyObject* /*self*/, PyObject* args);
    static PyObject* py_tks_log(PyObject* /*self*/, PyObject* args);
    static PyObject* py_tks_get_instruments(PyObject* /*self*/, PyObject* /*args*/);
    static PyObject* py_tks_get_account(PyObject* /*self*/, PyObject* /*args*/);
    static PyObject* py_tks_get_position(PyObject* /*self*/, PyObject* args);
    static PyObject* py_tks_send_order(PyObject* /*self*/, PyObject* args);
    static PyObject* py_tks_cancel_order(PyObject* /*self*/, PyObject* args);
    static PyObject* py_tks_get_version(PyObject* /*self*/, PyObject* /*args*/);
    static PyObject* py_tks_now(PyObject* /*self*/, PyObject* /*args*/);

    static PyMethodDef g_tksMethods[] = {
        {"get_price",       py_tks_get_price,       METH_VARARGS, "Get price dict for a given instrument code"},
        {"get_kline",       py_tks_get_kline,       METH_VARARGS, "Get kline list for a given instrument code and period"},
        {"log",             py_tks_log,             METH_VARARGS, "Log a message via the C++ logging system"},
        {"get_instruments", py_tks_get_instruments, METH_NOARGS,  "Get list of available instrument dicts"},
        {"get_account",     py_tks_get_account,     METH_NOARGS,  "Get account summary dict"},
        {"get_position",    py_tks_get_position,    METH_VARARGS, "Get position dict for a given instrument code"},
        {"send_order",      py_tks_send_order,      METH_VARARGS, "Send an order: (code, direction, price, volume)"},
        {"cancel_order",    py_tks_cancel_order,    METH_VARARGS, "Cancel an order by order_id"},
        {"get_version",     py_tks_get_version,     METH_NOARGS,  "Get TKS module version string"},
        {"now",             py_tks_now,             METH_NOARGS,  "Get current time string (yyyy-MM-dd HH:mm:ss)"},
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

        // Return a properly structured price dict.
        // Real data will be plugged in when the market data service is connected.
        PyObject* pDict = PyDict_New();
        PyDict_SetItemString(pDict, "code",      PyUnicode_FromString(code));
        PyDict_SetItemString(pDict, "last",      PyFloat_FromDouble(0.0));
        PyDict_SetItemString(pDict, "open",      PyFloat_FromDouble(0.0));
        PyDict_SetItemString(pDict, "high",      PyFloat_FromDouble(0.0));
        PyDict_SetItemString(pDict, "low",       PyFloat_FromDouble(0.0));
        PyDict_SetItemString(pDict, "close",     PyFloat_FromDouble(0.0));
        PyDict_SetItemString(pDict, "volume",    PyLong_FromLong(0));
        PyDict_SetItemString(pDict, "timestamp", PyUnicode_FromString(""));
        return pDict;
    }

    static PyObject* py_tks_get_kline(PyObject* /*self*/, PyObject* args)
    {
        const char* code   = NULL;
        const char* period = NULL;
        r_int32 nCount = 100;
        if (!PyArg_ParseTuple(args, "ss|i", &code, &period, &nCount))
        {
            return NULL;
        }

        // Return a properly structured kline list.
        // Each element is a dict with time/open/high/low/close/volume.
        // Real data will be plugged in when the market data service is connected.
        (void)code;
        (void)period;
        (void)nCount;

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
        // Return a list of instrument dicts: {code, name, exchange}.
        // Real data will be populated when the market data service is connected.
        PyObject* pList = PyList_New(0);
        return pList;
    }

    static PyObject* py_tks_get_account(PyObject* /*self*/, PyObject* /*args*/)
    {
        // Return account summary dict.
        // Real data will be plugged in when the trading service is connected.
        PyObject* pDict = PyDict_New();
        PyDict_SetItemString(pDict, "balance",   PyFloat_FromDouble(0.0));
        PyDict_SetItemString(pDict, "available", PyFloat_FromDouble(0.0));
        PyDict_SetItemString(pDict, "frozen",    PyFloat_FromDouble(0.0));
        PyDict_SetItemString(pDict, "profit",    PyFloat_FromDouble(0.0));
        return pDict;
    }

    static PyObject* py_tks_get_position(PyObject* /*self*/, PyObject* args)
    {
        const char* code = NULL;
        if (!PyArg_ParseTuple(args, "s", &code))
        {
            return NULL;
        }

        // Return position dict for the given instrument.
        // Real data will be plugged in when the trading service is connected.
        PyObject* pDict = PyDict_New();
        PyDict_SetItemString(pDict, "code",      PyUnicode_FromString(code));
        PyDict_SetItemString(pDict, "direction", PyUnicode_FromString("none"));
        PyDict_SetItemString(pDict, "volume",    PyLong_FromLong(0));
        PyDict_SetItemString(pDict, "price",     PyFloat_FromDouble(0.0));
        PyDict_SetItemString(pDict, "profit",    PyFloat_FromDouble(0.0));
        return pDict;
    }

    static PyObject* py_tks_send_order(PyObject* /*self*/, PyObject* args)
    {
        const char* code      = NULL;
        const char* direction = NULL;
        double dPrice         = 0.0;
        r_int32 nVolume         = 0;
        if (!PyArg_ParseTuple(args, "ssdi", &code, &direction, &dPrice, &nVolume))
        {
            return NULL;
        }

        // Simulation mode — order is accepted but not sent to a live trading server.
        // Real order routing will be plugged in when the trading service is connected.
        LOGI_FUNC("[strategy] send_order: code={}, dir={}, price={}, vol={}",
            code, direction, dPrice, nVolume);

        PyObject* pDict = PyDict_New();
        PyDict_SetItemString(pDict, "order_id", PyUnicode_FromString(""));
        PyDict_SetItemString(pDict, "status",   PyUnicode_FromString("simulated"));
        PyDict_SetItemString(pDict, "message",  PyUnicode_FromString(
            "Order received in simulation mode (no live trading connection)"));
        return pDict;
    }

    static PyObject* py_tks_cancel_order(PyObject* /*self*/, PyObject* args)
    {
        const char* pszOrderID = NULL;
        if (!PyArg_ParseTuple(args, "s", &pszOrderID))
        {
            return NULL;
        }

        LOGI_FUNC("[strategy] cancel_order: {}", pszOrderID);

        // Simulation mode — no real orders to cancel.
        Py_RETURN_FALSE;
    }

    static PyObject* py_tks_get_version(PyObject* /*self*/, PyObject* /*args*/)
    {
        return PyUnicode_FromString("1.0.0");
    }

    static PyObject* py_tks_now(PyObject* /*self*/, PyObject* /*args*/)
    {
        QString qsNow = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
        return PyUnicode_FromString(qsNow.toUtf8().constData());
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

        // Module constants
        PyModule_AddStringConstant(pModule, "__version__", "1.0.0");
        PyModule_AddIntConstant(pModule, "DIR_LONG",  1);
        PyModule_AddIntConstant(pModule, "DIR_SHORT", 2);

        LOGI_FUNC("tks module created (v1.0.0)");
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
