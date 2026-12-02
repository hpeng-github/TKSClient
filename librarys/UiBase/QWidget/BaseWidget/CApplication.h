#ifndef __TKB_LIBRARY_BASEWIDGET_APPLICATION_H__
#define __TKB_LIBRARY_BASEWIDGET_APPLICATION_H__

namespace tkb
{
    class DLL_TRANS_BASEWIDGET CApplication : public QApplication
    {
    public:
        CApplication(r_int32 &argc, char **argv);
        virtual ~CApplication();
    
    };
}
#endif