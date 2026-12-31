#ifndef __TKC_STRATEGYENGINE_CPythonOutputCapture_H__
#define __TKC_STRATEGYENGINE_CPythonOutputCapture_H__

namespace tkc
{
    class CPythonOutputCapture
    {
    public:
        CPythonOutputCapture();
        ~CPythonOutputCapture();

        CPythonOutputCapture(const CPythonOutputCapture&) = delete;
        CPythonOutputCapture& operator=(const CPythonOutputCapture&) = delete;

        void install();
        void uninstall();

        QString takeStdout();
        QString takeStderr();

        void appendStdout(const QString& text);
        void appendStderr(const QString& text);

    private:
        QString     m_qsStdout;
        QString     m_qsStderr;
        tku::RWMutex     m_mutex;        // 保护 m_qsStdout/m_qsStderr 的线程安全
        void*       m_pOldStdout;   // PyObject*
        void*       m_pOldStderr;   // PyObject*
        void*       m_pStdoutWriter; // PyObject*
        void*       m_pStderrWriter; // PyObject*
        bool        m_bInstalled;
    };
}

#endif // __TKC_STRATEGYENGINE_CPythonOutputCapture_H__
