#include "Trigger.h"

#include "OverlayChannels.h"

#include <QString>

#include <array>
#include <optional>
#include <utility>

namespace fourclip {

namespace {

const std::array<std::pair<Trigger::When, QLatin1String>, 2> WhenNames{{
    {Trigger::When::OnAir, QLatin1String("onAir")},
    {Trigger::When::OffAir, QLatin1String("offAir")},
}};

const std::array<std::pair<Trigger::Action, QLatin1String>, 6> ActionNames{{
    {Trigger::Action::OverlayIn, QLatin1String("overlayIn")},
    {Trigger::Action::OverlayOut, QLatin1String("overlayOut")},
    {Trigger::Action::StartRecording, QLatin1String("startRecording")},
    {Trigger::Action::StopRecording, QLatin1String("stopRecording")},
    {Trigger::Action::PluginAction, QLatin1String("pluginAction")},
    {Trigger::Action::SendWebhook, QLatin1String("sendWebhook")},
}};

template<typename Value, std::size_t Size>
QString nameOf(const std::array<std::pair<Value, QLatin1String>, Size> &names, Value value)
{
    for (const auto &[candidate, name] : names) {
        if (candidate == value)
            return name;
    }
    return {};
}

template<typename Value, std::size_t Size>
std::optional<Value> valueOf(const std::array<std::pair<Value, QLatin1String>, Size> &names, const QString &name)
{
    for (const auto &[candidate, candidateName] : names) {
        if (candidateName == name)
            return candidate;
    }
    return std::nullopt;
}

bool hasTarget(Trigger::Action action, const QString &pluginAction, const QString &webhook)
{
    if (action == Trigger::Action::PluginAction)
        return !pluginAction.isEmpty();
    if (action == Trigger::Action::SendWebhook)
        return !webhook.isEmpty();
    return true;
}

// Gatilho de overlay num canal que não existe mais (o OV4 dos presets antigos) sai ao abrir.
bool channelExists(Trigger::Action action, int channel)
{
    const bool usesChannel = action == Trigger::Action::OverlayIn || action == Trigger::Action::OverlayOut;
    return !usesChannel || isOverlayChannel(channel);
}

} // namespace

QVariantList Trigger::toList(const QList<Trigger> &triggers)
{
    QVariantList list;
    for (const Trigger &trigger : triggers) {
        list.append(QVariantMap{
            {QStringLiteral("when"), nameOf(WhenNames, trigger.when)},
            {QStringLiteral("action"), nameOf(ActionNames, trigger.action)},
            {QStringLiteral("channel"), trigger.channel},
            {QStringLiteral("input"), trigger.input},
            {QStringLiteral("pluginAction"), trigger.pluginAction},
            {QStringLiteral("webhook"), trigger.webhook},
        });
    }
    return list;
}

QList<Trigger> Trigger::fromList(const QVariantList &list)
{
    QList<Trigger> triggers;
    for (const QVariant &value : list) {
        const QVariantMap map = value.toMap();
        const auto when = valueOf(WhenNames, map.value(QStringLiteral("when")).toString());
        const auto action = valueOf(ActionNames, map.value(QStringLiteral("action")).toString());
        if (!when || !action)
            continue;
        const QString pluginAction = map.value(QStringLiteral("pluginAction")).toString();
        const QString webhook = map.value(QStringLiteral("webhook")).toString();
        const int channel = map.value(QStringLiteral("channel"), 0).toInt();
        if (!hasTarget(*action, pluginAction, webhook) || !channelExists(*action, channel))
            continue;
        triggers.append({*when, *action, channel, map.value(QStringLiteral("input"), NoInput).toInt(), pluginAction,
                         webhook});
    }
    return triggers;
}

} // namespace fourclip
