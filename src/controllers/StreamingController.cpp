#include "StreamingController.h"

#include "Logging.h"

#include <QUuid>

#include <utility>

namespace take {

StreamingController::StreamingController(SecretStore *secrets, QObject *parent)
    : StreamingController(secrets, EffectiveMix(), parent)
{
}

StreamingController::StreamingController(SecretStore *secrets, EffectiveMix effectiveMix, QObject *parent)
    : QObject(parent)
    , m_secrets(secrets)
    , m_effectiveMix(std::move(effectiveMix))
{
    Q_ASSERT(secrets);
}

void StreamingController::reset(const StreamSettings &settings)
{
    m_settings = settings;
    emit changed();
}

QVariantList StreamingController::destinations() const
{
    QVariantList list;
    for (const StreamDestination &destination : m_settings.destinations) {
        QVariantMap map = destination.toMap();
        const bool key = hasKey(destination.id);
        map.insert(QStringLiteral("name"), displayName(destination));
        map.insert(QStringLiteral("effectiveServer"), destination.effectiveServer());
        map.insert(QStringLiteral("hasKey"), key);
        map.insert(QStringLiteral("problem"), destination.problem(key));
        map.insert(QStringLiteral("megabits"), destination.megabits());
        map.insert(QStringLiteral("audioMixEffective"), resolveMix(m_effectiveMix, destination.audioMix));
        list.append(map);
    }
    return list;
}

void StreamingController::setReconnect(bool on)
{
    if (m_settings.reconnect == on)
        return;
    m_settings.reconnect = on;
    emit changed();
}

void StreamingController::setRecordWithStream(bool on)
{
    if (m_settings.recordWithStream == on)
        return;
    m_settings.recordWithStream = on;
    emit changed();
}

QString StreamingController::addDestination(const QString &service)
{
    if (!canAddDestination())
        return {};
    StreamDestination destination =
        StreamDestination::fromMap({{QStringLiteral("service"), service}});
    destination.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    m_settings.destinations.append(destination);
    emit changed();
    return destination.id;
}

void StreamingController::removeDestination(const QString &id)
{
    const qsizetype removed = m_settings.destinations.removeIf(
        [&id](const StreamDestination &destination) { return destination.id == id; });
    if (removed == 0)
        return;
    m_secrets->remove(secretKey(id));
    emit changed();
}

void StreamingController::updateDestination(const QString &id, const QVariantMap &fields)
{
    StreamDestination *destination = find(id);
    if (!destination)
        return;
    QVariantMap merged = destination->toMap();
    for (auto it = fields.cbegin(); it != fields.cend(); ++it) {
        const bool refusedUrl = it.key() == QLatin1String("watchUrl") && !acceptsWatchUrl(it.value().toString());
        if (!refusedUrl)
            merged.insert(it.key(), it.value());
    }
    merged.insert(QStringLiteral("id"), id); // o id não muda: ele aponta para a chave
    const StreamDestination updated = StreamDestination::fromMap(merged);
    if (updated == *destination)
        return;
    *destination = updated;
    emit changed();
}

void StreamingController::setKey(const QString &id, const QString &key)
{
    if (!find(id))
        return;
    if (key.trimmed().isEmpty())
        m_secrets->remove(secretKey(id));
    else if (!m_secrets->write(secretKey(id), key.trimmed()))
        qCWarning(lcOutput) << "Chave de transmissão não foi guardada";
    emit changed();
}

bool StreamingController::hasKey(const QString &id) const
{
    return !m_secrets->read(secretKey(id)).isEmpty();
}

bool StreamingController::acceptsWatchUrl(const QString &text) const
{
    return text.trimmed().isEmpty() || !StreamDestination::cleanWatchUrl(text).isEmpty();
}

QList<StreamTarget> StreamingController::targets(QString *error) const
{
    QList<StreamTarget> result;
    for (const StreamDestination &destination : m_settings.destinations) {
        if (!destination.enabled)
            continue;
        const QString problem = destination.problem(hasKey(destination.id));
        if (!problem.isEmpty()) {
            *error = tr("%1: %2").arg(displayName(destination), problem);
            return {};
        }
        result.append(targetFor(destination));
    }
    if (result.isEmpty())
        *error = tr("Nenhum destino de transmissão ligado. Ligue um em Configurações › Transmissão.");
    return result;
}

StreamDestination *StreamingController::find(const QString &id)
{
    for (StreamDestination &destination : m_settings.destinations) {
        if (destination.id == id)
            return &destination;
    }
    return nullptr;
}

QString StreamingController::displayName(const StreamDestination &destination)
{
    switch (destination.service) {
    case StreamDestination::Service::YouTube: return tr("YouTube");
    case StreamDestination::Service::Facebook: return tr("Facebook Live");
    case StreamDestination::Service::Custom: return tr("RTMP personalizado");
    }
    return {};
}

StreamTarget StreamingController::targetFor(const StreamDestination &destination) const
{
    const StreamDestination::Profile profile = destination.profile();
    StreamTarget target;
    target.name = displayName(destination);
    target.server = destination.effectiveServer();
    target.key = m_secrets->read(secretKey(destination.id));
    target.width = profile.width;
    target.height = profile.height;
    target.videoKbps = profile.videoKbps;
    target.audioKbps = destination.audioKbps;
    target.audioMix = resolveMix(m_effectiveMix, destination.audioMix);
    target.hardwareEncoder = destination.encoder == StreamDestination::Encoder::Hardware;
    target.reconnect = m_settings.reconnect;
    return target;
}

QString StreamingController::secretKey(const QString &id)
{
    return QStringLiteral("stream-key/%1").arg(id);
}

} // namespace take
