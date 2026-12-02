#include "CDockingStateReader.h"

namespace tkb
{
    /************************************************************************/
    /* class CDockingStateReader                                            */
    /************************************************************************/
    CDockingStateReader::CDockingStateReader()
    {

    }

    r_int32 CDockingStateReader::fileVersion() const
    {
        return m_nFileVersion;
    }

    void CDockingStateReader::setFileVersion(r_int32 nFileVersion)
    {
        m_nFileVersion = nFileVersion;
    }
} // namespace tkb
// EOF CDockingStateReader.cpp
