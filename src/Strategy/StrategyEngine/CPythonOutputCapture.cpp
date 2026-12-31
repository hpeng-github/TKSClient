#include "stdafx.h"
#include "CPythonOutputCapture.h"
#include <utils/Log/CLogCenter.h>

namespace tkc
{
    typedef struct {
        PyObject_HEAD
        CPythonOutputCapture* pCapture;
        r_int32               bIsStderr;
    } CaptureWriterObject;

    static PyObject* py_capture_write(PyObject* self, PyObject* args);
    static PyObject* py_capture_flush(PyObject* self, PyObject* args);

    static PyMethodDef g_captureMethods[] = {
        {"write", py_capture_write, METH_VARARGS, "Write text to capture buffer"},
        {"flush", py_capture_flush, METH_NOARGS,  "Flush (no-op)"},
        {NULL,    NULL,             0,            NULL}
    };

    static PyTypeObject g_captureWriterType = {
        PyVarObject_HEAD_INIT(NULL, 0)
    };

    static bool g_bTypeReady = false;

    static void ensureTypeReady()
    {
        if (g_bTypeReady)
        {
            return;
        }
        g_captureWriterType.tp_name      = "tks_internal.CaptureWriter";
        g_captureWriterType.tp_basicsize = sizeof(CaptureWriterObject);
        g_captureWriterType.tp_flags     = Py_TPFLAGS_DEFAULT;
        g_captureWriterType.tp_methods   = g_captureMethods;
        g_captureWriterType.tp_doc       = "Internal capture writer for stdout/stderr redirect";
        g_captureWriterType.tp_new       = PyType_GenericNew;

        if (PyType_Ready(&g_captureWriterType) >= 0)
        {
            g_bTypeReady = true;
        }
    }

    static PyObject* createWriter(CPythonOutputCapture* pCapture, r_int32 bIsStderr)
    {
        ensureTypeReady();
        if (!g_bTypeReady)
        {
            return NULL;
        }
        CaptureWriterObject* pObj = PyObject_New(CaptureWriterObject, &g_captureWriterType);
        if (pObj == NULL)
        {
            return NULL;
        }
        pObj->pCapture = pCapture;
        pObj->bIsStderr = bIsStderr;
        return (PyObject*)pObj;
    }

    static PyObject* py_capture_write(PyObject* self, PyObject* args)
    {
        const char* text = NULL;
        if (!PyArg_ParseTuple(args, "s", &text))
        {
            return NULL;
        }
        CaptureWriterObject* pObj = (CaptureWriterObject*)self;
        if (pObj != NULL && pObj->pCapture != NULL)
        {
            QString qsText = QString::fromUtf8(text);
            if (pObj->bIsStderr)
            {
                pObj->pCapture->appendStderr(qsText);
            }
            else
            {
                pObj->pCapture->appendStdout(qsText);
            }
        }
        Py_RETURN_NONE;
    }

    static PyObject* py_capture_flush(PyObject* /*self*/, PyObject* /*args*/)
    {
        Py_RETURN_NONE;
    }

    CPythonOutputCapture::CPythonOutputCapture()
        : m_qsStdout()
        , m_qsStderr()
        , m_pOldStdout(NULL)
        , m_pOldStderr(NULL)
        , m_pStdoutWriter(NULL)
        , m_pStderrWriter(NULL)
        , m_bInstalled(false)
    {
    }

    CPythonOutputCapture::~CPythonOutputCapture()
    {
        if (m_bInstalled)
        {
            spdlog::warn("CPythonOutputCapture destroyed without uninstall() being called");
        }
    }

    void CPythonOutputCapture::install()
    {
        if (m_bInstalled)
        {
            return;
        }

        PyObject* pSysModule = PyImport_ImportModule("sys");
        if (pSysModule == NULL)
        {
            spdlog::error("CPythonOutputCapture::install() - failed to import sys module");
            return;
        }

        m_pOldStdout = PySys_GetObject("stdout");
        Py_XINCREF((PyObject*)m_pOldStdout);

        m_pOldStderr = PySys_GetObject("stderr");
        Py_XINCREF((PyObject*)m_pOldStderr);

        m_pStdoutWriter = createWriter(this, 0);
        m_pStderrWriter = createWriter(this, 1);

        if (m_pStdoutWriter != NULL)
        {
            PySys_SetObject("stdout", (PyObject*)m_pStdoutWriter);
        }
        if (m_pStderrWriter != NULL)
        {
            PySys_SetObject("stderr", (PyObject*)m_pStderrWriter);
        }

        Py_DECREF(pSysModule);
        m_bInstalled = true;
    }

    void CPythonOutputCapture::uninstall()
    {
        if (!m_bInstalled)
        {
            return;
        }

        if (m_pOldStdout != NULL)
        {
            PySys_SetObject("stdout", (PyObject*)m_pOldStdout);
            Py_XDECREF((PyObject*)m_pOldStdout);
            m_pOldStdout = NULL;
        }
        if (m_pOldStderr != NULL)
        {
            PySys_SetObject("stderr", (PyObject*)m_pOldStderr);
            Py_XDECREF((PyObject*)m_pOldStderr);
            m_pOldStderr = NULL;
        }

        Py_XDECREF((PyObject*)m_pStdoutWriter);
        Py_XDECREF((PyObject*)m_pStderrWriter);
        m_pStdoutWriter = NULL;
        m_pStderrWriter = NULL;

        m_bInstalled = false;
    }

    QString CPythonOutputCapture::takeStdout()
    {
        tku::WriteLock wl(m_mutex);
        QString qsResult = m_qsStdout;
        m_qsStdout.clear();
        return qsResult;
    }

    QString CPythonOutputCapture::takeStderr()
    {
        tku::WriteLock wl(m_mutex);
        QString qsResult = m_qsStderr;
        m_qsStderr.clear();
        return qsResult;
    }

    void CPythonOutputCapture::appendStdout(const QString& text)
    {
        tku::WriteLock wl(m_mutex);
        m_qsStdout += text;
    }

    void CPythonOutputCapture::appendStderr(const QString& text)
    {
        tku::WriteLock wl(m_mutex);
        m_qsStderr += text;
    }
}
