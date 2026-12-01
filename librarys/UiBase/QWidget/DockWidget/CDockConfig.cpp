#include "CDockConfig.h"
#include <utils/Template/CAutoSingletonT.hpp>
#include <UiBase/UiResource/CThemeManager.h>
#include <UiBase/UiResource/CStyleSheetCenter.h>

IMPL_AUTOSINGLETONT(tkb::CDockConfig);

namespace tkb
{
    EDockAttributes CDockConfig::m_attributes = Attr_DefaultNonOpaque;
    EDockAutoHideFlags CDockConfig::m_autoHideFlags = AutoHide_Default;
    /************************************************************************/
    /* class CDockConfig                                                   */
    /************************************************************************/
    CDockConfig::CDockConfig()
    {

    }

    CDockConfig::~CDockConfig()
    {

    }

    EDockAttributes CDockConfig::attributes()
    {
        return m_attributes;
    }

    bool CDockConfig::testAttribute(EDockAttribute eAttribute)
    {
        return attributes().testFlag(eAttribute);
    }

    void CDockConfig::setAttribute(EDockAttribute eAttribute, bool bOn /*= true*/)
    {
        setFlag(m_attributes, eAttribute, bOn);
    }

    void CDockConfig::setAttributes(EDockAttributes eAttributes)
    {
        m_attributes = eAttributes;
    }

    EDockAutoHideFlags CDockConfig::autoHideFlags()
    {
        return m_autoHideFlags;
    }

    bool CDockConfig::testAutoHideFlag(EDockAutoHideFlag eFlag)
    {
        return autoHideFlags().testFlag(eFlag);
    }

    void CDockConfig::setAutoHideFlag(EDockAutoHideFlag eFlag, bool bOn /*= true*/)
    {
        setFlag(m_autoHideFlags, eFlag, bOn);
    }

    void CDockConfig::setAutoHideFlags(EDockAutoHideFlags eFlags)
    {
        m_autoHideFlags = eFlags;
    }

}