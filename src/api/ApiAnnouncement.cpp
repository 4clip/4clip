#include "ApiAnnouncement.h"

namespace take {

namespace {

// Os primeiros `maxBytes` do texto em UTF-8, sem partir um caractere (nem um par substituto).
QByteArray utf8Prefix(const QString &text, int maxBytes)
{
    QByteArray bytes;
    for (qsizetype i = 0; i < text.size(); ++i) {
        const qsizetype length = text.at(i).isHighSurrogate() && i + 1 < text.size() ? 2 : 1;
        const QByteArray next = text.mid(i, length).toUtf8();
        if (bytes.size() + next.size() > maxBytes)
            break;
        bytes.append(next);
        i += length - 1;
    }
    return bytes;
}

} // namespace

ApiAnnouncement::ApiAnnouncement(std::unique_ptr<ServiceAnnouncer> announcer, QString takeVersion)
    : m_announcer(std::move(announcer))
    , m_takeVersion(std::move(takeVersion))
{
    m_retry.setSingleShot(true);
    m_retry.setInterval(RetryMs);
    QObject::connect(&m_retry, &QTimer::timeout, &m_retry, [this] { apply(); });
    if (m_announcer)
        m_announcer->setLostHandler([this] { lost(); });
}

ApiAnnouncement::~ApiAnnouncement()
{
    update({});
    if (m_announcer)
        m_announcer->setLostHandler({});
}

void ApiAnnouncement::update(const ApiEndpoint &endpoint)
{
    m_wanted = announcementFor(endpoint);
    apply();
}

void ApiAnnouncement::apply()
{
    if (!m_announcer || m_wanted == m_current)
        return;
    m_retry.stop();
    if (!m_wanted) {
        m_announcer->withdraw();
        m_current.reset();
        return;
    }
    if (m_announcer->announce(*m_wanted)) {
        m_current = m_wanted;
        return;
    }
    m_current.reset();
    m_retry.start();
}

void ApiAnnouncement::lost()
{
    m_current.reset();
    if (m_wanted)
        m_retry.start();
}

std::optional<ServiceAnnouncement> ApiAnnouncement::announcementFor(const ApiEndpoint &endpoint) const
{
    if (endpoint.webSocketPort <= 0)
        return std::nullopt;
    const QString name = endpoint.name.isEmpty() ? QStringLiteral("Take") : endpoint.name;
    ServiceAnnouncement announcement;
    announcement.type = ServiceType;
    announcement.name = QString::fromUtf8(utf8Prefix(name, MaxInstanceNameBytes));
    announcement.port = endpoint.webSocketPort;
    announcement.txt = {{"name", utf8Prefix(name, MaxTxtNameBytes)},
                        {"protocol", QByteArray::number(ProtocolVersion)},
                        {"version", m_takeVersion.toUtf8()}};
    if (endpoint.httpPort > 0)
        announcement.txt.append({"http", QByteArray::number(endpoint.httpPort)});
    return announcement;
}

} // namespace take
