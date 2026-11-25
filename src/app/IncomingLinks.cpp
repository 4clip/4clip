#include "IncomingLinks.h"

#include "UrlSchemeRegistration.h"

#include <QCoreApplication>

namespace fourclip {

IncomingLinks::IncomingLinks(QCoreApplication *application, QObject *parent)
    : QObject(parent)
    , m_relay(LinkRelay::defaultServerName())
{
    Q_ASSERT(application);
    application->installEventFilter(&m_inbox);
    connect(&m_relay, &LinkRelay::received, &m_inbox, &OpenUrlEventFilter::deliver);
    m_relay.listen();
    m_inbox.deliver(LinkRelay::linkIn(application->arguments()));
    UrlSchemeRegistration::registerForCurrentUser();
}

bool IncomingLinks::handedOver(const QStringList &arguments)
{
    return LinkRelay::send(LinkRelay::defaultServerName(), LinkRelay::linkIn(arguments));
}

} // namespace fourclip
