#include "Trigger.h"

#include <QString>

#include <array>
#include <optional>
#include <utility>

namespace take {

namespace {

const std::array<std::pair<Trigger::When, QLatin1String>, 2> WhenNames{{
    {Trigger::When::OnAir, QLatin1String("onAir")},
    {Trigger::When::OffAir, QLatin1String("offAir")},
}};

const std::array<std::pair<Trigger::Action, QLatin1String>, 5> ActionNames{{
    {Trigger::Action::OverlayIn, QLatin1String("overlayIn")},
    {Trigger::Action::OverlayOut, QLatin1String("overlayOut")},
    {Trigger::Action::StartRecording, QLatin1String("startRecording")},
    {Trigger::Action::StopRecording, QLatin1String("stopRecording")},
    {Trigger::Action::PluginAction, QLatin1String("pluginAction")},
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
        if (*action == Trigger::Action::PluginAction && pluginAction.isEmpty())
            continue;
        triggers.append({*when, *action, map.value(QStringLiteral("channel"), 0).toInt(),
                         map.value(QStringLiteral("input"), NoInput).toInt(), pluginAction});
    }
    return triggers;
}

} // namespace take
