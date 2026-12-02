#include "stdafx_3rd.h"
/**
 *  XtProtocolHandler.cpp
 *
 *  @since  2026-11-16
 */
#include "stdafx_3rd.h"
#include "declspec_3rd.hpp"
#include "XtProtocolHandler.h"

namespace tkn::xt {

XtProtocolHandler::XtProtocolHandler()
{
    // Default: no compression, no encryption
    // Application can change via setCompress/setEncrypt
}

void XtProtocolHandler::onRawData(ByteSpan data)
{
    m_framer.feed(data);
}

std::optional<DecodedMessage> XtProtocolHandler::nextMessage()
{
    std::optional<XtRawFrame> frame = m_framer.nextFrame();
    if (!frame)
        return std::nullopt;

    return m_codec.decode(frame->header, frame->payload);
}

ByteVec XtProtocolHandler::encode(const OutboundMessage& msg)
{
    return m_codec.encode(msg);
}

bool XtProtocolHandler::onSessionReady(TcpSessionPtr session)
{
    (void)session;
    // Xt handshake can be performed here if needed
    // For now, accept all connections
    return true;
}

void XtProtocolHandler::onSessionClosing(TcpSessionPtr session)
{
    (void)session;
    m_framer.reset();
}

} // namespace tkn::xt
