#ifndef __TKB_LIBRARY_CUSTOMWIDGET_CDOCKINGSTATEREADER_H__
#define __TKB_LIBRARY_CUSTOMWIDGET_CDOCKINGSTATEREADER_H__

#include <QXmlStreamReader>

namespace tkb
{
    class DLL_TRANS_DOCKWIDGET CDockingStateReader : public QXmlStreamReader
    {
    private:
        using QXmlStreamReader::QXmlStreamReader;
        r_int32 m_nFileVersion;

    public:
        CDockingStateReader();

        r_int32 fileVersion() const;
        void setFileVersion(r_int32 nFileVersion);
    };
} // namespace tkb
#endif // __TKB_LIBRARY_CUSTOMWIDGET_CDOCKINGSTATEREADER_H__
