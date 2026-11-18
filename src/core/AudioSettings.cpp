#include "AudioSettings.h"

#include <QtGlobal>

namespace take {

AudioSettings AudioSettings::clamped() const
{
    AudioSettings result = *this;
    result.syncOffsetMs = qBound(MinSyncOffsetMs, syncOffsetMs, MaxSyncOffsetMs);
    result.referenceDb = qBound(MinReferenceDb, referenceDb, MaxReferenceDb);
    return result;
}

QVariantMap AudioSettings::toMap() const
{
    return {
        {QStringLiteral("monitorDevice"), monitorDevice},
        {QStringLiteral("syncOffsetMs"), syncOffsetMs},
        {QStringLiteral("mono"), mono},
        {QStringLiteral("referenceDb"), referenceDb},
    };
}

AudioSettings AudioSettings::fromMap(const QVariantMap &map)
{
    AudioSettings settings;
    settings.monitorDevice = map.value(QStringLiteral("monitorDevice")).toString();
    settings.syncOffsetMs = map.value(QStringLiteral("syncOffsetMs"), settings.syncOffsetMs).toInt();
    settings.mono = map.value(QStringLiteral("mono"), settings.mono).toBool();
    settings.referenceDb = map.value(QStringLiteral("referenceDb"), settings.referenceDb).toInt();
    return settings.clamped();
}

} // namespace take
