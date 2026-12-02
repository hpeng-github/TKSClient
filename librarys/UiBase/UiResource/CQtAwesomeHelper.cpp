#include "CQtAwesomeHelper.h"
#include <utils/Template/CAutoSingletonT.hpp>
#include <QtAwesome/QtAwesome.h>

IMPL_AUTOSINGLETONT(tkb::CQtAwesomeHelper);

namespace tkb
{

class CQtAwesomeHelperPrivate
{
public:
    fa::QtAwesome* m_pAwesome = nullptr;
    bool m_bInited = false;
};

CQtAwesomeHelper::CQtAwesomeHelper()
    : m_pImpl(new CQtAwesomeHelperPrivate())
{
}

CQtAwesomeHelper::~CQtAwesomeHelper()
{
    delete m_pImpl->m_pAwesome;
    delete m_pImpl;
}

void CQtAwesomeHelper::init()
{
    if (m_pImpl->m_bInited)
        return;

    m_pImpl->m_pAwesome = new fa::QtAwesome();
    m_pImpl->m_pAwesome->initFontAwesome();
    m_pImpl->m_bInited = true;
}

QIcon CQtAwesomeHelper::icon(r_int32 style, r_int32 character, const QVariantMap& options)
{
    if (!m_pImpl->m_bInited)
        init();
    if (!m_pImpl->m_pAwesome)
        return QIcon();
    return m_pImpl->m_pAwesome->icon(style, character, options);
}

QIcon CQtAwesomeHelper::icon(const QString& name, const QVariantMap& options)
{
    if (!m_pImpl->m_bInited)
        init();
    if (!m_pImpl->m_pAwesome)
        return QIcon();
    return m_pImpl->m_pAwesome->icon(name, options);
}

} // namespace tkb
