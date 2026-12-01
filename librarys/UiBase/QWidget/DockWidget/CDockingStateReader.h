#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CDOCKINGSTATEREADER_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CDOCKINGSTATEREADER_H__

#include <QXmlStreamReader>

namespace tkb
{
    class DLL_TRANS_DOCKWIDGET CDockingStateReader : public QXmlStreamReader
    {
    private:
        using QXmlStreamReader::QXmlStreamReader;
        int m_nFileVersion;

    public:
        CDockingStateReader();

        int fileVersion() const;
        void setFileVersion(int nFileVersion);
    };
} // namespace tkb
#endif // __TKB_LIBRARY_CUSTOMWIDGET_CDOCKINGSTATEREADER_H__
