#include "stdafx.h"
/**
 *  XtRpcDispatcher.cpp
 *
 *  @since  2026-11-16
 */
#include "stdafx_3rd.h"
#include "declspec_3rd.hpp"
#include "XtRpcDispatcher.h"

namespace tkn::xt {

void XtRpcDispatcher::registerHandler(std::uint16_t cmd, Handler handler)
{
    std::unique_lock<std::shared_mutex> lk(m_mutex);
    m_handlers[cmd] = std::move(handler);
}

void XtRpcDispatcher::unregisterHandler(std::uint16_t cmd)
{
    std::unique_lock<std::shared_mutex> lk(m_mutex);
    m_handlers.erase(cmd);
}

void XtRpcDispatcher::dispatch(const DecodedMessage& msg, TcpSessionPtr session)
{
    Handler handler;
    {
        std::shared_lock<std::shared_mutex> lk(m_mutex);
        std::unordered_map<std::uint16_t, Handler>::iterator it = m_handlers.find(msg.cmd);
        if (it != m_handlers.end())
            handler = it->second;
    }

    if (handler) {
        handler(msg, std::move(session));
    }
    // If no handler registered, silently drop (or could send error response)
}

std::size_t XtRpcDispatcher::handlerCount() const
{
    std::shared_lock<std::shared_mutex> lk(m_mutex);
    return m_handlers.size();
}

} // namespace tkn::xt
