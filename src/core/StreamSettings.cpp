#include "StreamSettings.h"

#include <QVariantList>

#include <algorithm>

namespace fourclip {

double StreamSettings::totalMegabits() const
{
    double total = 0.0;
    for (const StreamDestination &destination : destinations) {
        if (destination.enabled)
            total += destination.megabits();
    }
    return total;
}

int StreamSettings::enabledCount() const
{
    return int(std::count_if(destinations.cbegin(), destinations.cend(),
                             [](const StreamDestination &destination) { return destination.enabled; }));
}

QList<int> StreamSettings::chosenMixes() const
{
    QList<int> mixes;
    for (const StreamDestination &destination : destinations) {
        if (destination.enabled)
            mixes.append(destination.audioMix);
    }
    return mixes;
}

QString StreamSettings::watchUrl() const
{
    for (const StreamDestination &destination : destinations) {
        if (destination.enabled && !destination.watchUrl.isEmpty())
            return destination.watchUrl;
    }
    return {};
}

QVariantMap StreamSettings::toMap() const
{
    QVariantList list;
    for (const StreamDestination &destination : destinations)
        list.append(destination.toMap());
    return {
        {QStringLiteral("destinations"), list},
        {QStringLiteral("reconnect"), reconnect},
        {QStringLiteral("recordWithStream"), recordWithStream},
    };
}

StreamSettings StreamSettings::fromMap(const QVariantMap &map)
{
    StreamSettings settings;
    for (const QVariant &value : map.value(QStringLiteral("destinations")).toList()) {
        if (settings.destinations.size() < MaxDestinations)
            settings.destinations.append(StreamDestination::fromMap(value.toMap()));
    }
    settings.reconnect = map.value(QStringLiteral("reconnect"), true).toBool();
    settings.recordWithStream = map.value(QStringLiteral("recordWithStream"), false).toBool();
    return settings;
}

} // namespace fourclip
