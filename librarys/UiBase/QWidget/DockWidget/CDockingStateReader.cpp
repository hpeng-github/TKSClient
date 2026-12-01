#include "CDockingStateReader.h"

namespace tkb
{
    /************************************************************************/
    /* class CDockingStateReader                                            */
    /************************************************************************/
    CDockingStateReader::CDockingStateReader()
    {

    }

    int CDockingStateReader::fileVersion() const
    {
        return m_nFileVersion;
    }

    void CDockingStateReader::setFileVersion(int nFileVersion)
    {
        m_nFileVersion = nFileVersion;
    }
} // namespace tkb
// EOF CDockingStateReader.cpp
