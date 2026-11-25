#include "ApiAnnouncement.h"

#include "Logging.h"

namespace fourclip {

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

ApiAnnouncement::ApiAnnouncement(std::unique_ptr<ServiceAnnouncer> announcer, QString fourclipVersion,
                                 UnconfirmedChanged unconfirmedChanged)
    : m_announcer(std::move(announcer))
    , m_fourclipVersion(std::move(fourclipVersion))
    , m_unconfirmedChanged(std::move(unconfirmedChanged))
{
    m_retry.setSingleShot(true);
    m_retry.setInterval(RetryMs);
    QObject::connect(&m_retry, &QTimer::timeout, &m_retry, [this] { apply(); });
    m_confirm.setSingleShot(true);
    m_confirm.setInterval(ConfirmTimeoutMs);
    QObject::connect(&m_confirm, &QTimer::timeout, &m_confirm, [this] { confirmTimedOut(); });
    if (m_announcer) {
        m_announcer->setLostHandler([this] { lost(); });
        m_announcer->setConfirmedHandler([this] { confirmed(); });
    }
}

// Quem quer saber da mudança (o ApiController) já está saindo: não é mais avisado.
ApiAnnouncement::~ApiAnnouncement()
{
    m_unconfirmedChanged = {};
    update({});
    if (m_announcer) {
        m_announcer->setLostHandler({});
        m_announcer->setConfirmedHandler({});
    }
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
        m_confirm.stop();
        setUnconfirmed(false);
        return;
    }
    m_confirm.start(); // antes do announce(): a confirmação pode chegar dentro dele
    if (m_announcer->announce(*m_wanted)) {
        m_current = m_wanted;
        return;
    }
    m_confirm.stop();
    m_current.reset();
    m_retry.start();
}

void ApiAnnouncement::lost()
{
    m_confirm.stop();
    m_current.reset();
    if (m_wanted)
        m_retry.start();
}

void ApiAnnouncement::confirmed()
{
    m_confirm.stop();
    setUnconfirmed(false);
}

void ApiAnnouncement::confirmTimedOut()
{
    qCWarning(lcApi) << "O sistema não confirmou o anúncio" << ServiceType << "em" << ConfirmTimeoutMs
                     << "ms; no macOS, confira a permissão Rede local do 4clip";
    setUnconfirmed(true);
}

void ApiAnnouncement::setUnconfirmed(bool unconfirmed)
{
    if (m_unconfirmed == unconfirmed)
        return;
    m_unconfirmed = unconfirmed;
    if (m_unconfirmedChanged)
        m_unconfirmedChanged();
}

std::optional<ServiceAnnouncement> ApiAnnouncement::announcementFor(const ApiEndpoint &endpoint) const
{
    if (endpoint.webSocketPort <= 0)
        return std::nullopt;
    const QString name = endpoint.name.isEmpty() ? QStringLiteral("4clip") : endpoint.name;
    ServiceAnnouncement announcement;
    announcement.type = ServiceType;
    announcement.name = QString::fromUtf8(utf8Prefix(name, MaxInstanceNameBytes));
    announcement.port = endpoint.webSocketPort;
    announcement.txt = {{"name", utf8Prefix(name, MaxTxtNameBytes)},
                        {"protocol", QByteArray::number(ProtocolVersion)},
                        {"version", m_fourclipVersion.toUtf8()}};
    if (endpoint.httpPort > 0)
        announcement.txt.append({"http", QByteArray::number(endpoint.httpPort)});
    return announcement;
}

} // namespace fourclip
