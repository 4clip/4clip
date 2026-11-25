#include "OutputSettings.h"

#include <QVariantList>

namespace fourclip {

namespace {

const QString ScreenPrefix = QStringLiteral("screen:");

struct NamedDestination
{
    OutputDestination::Kind kind;
    QLatin1String key;
};

constexpr NamedDestination NamedDestinations[] = {
    {OutputDestination::Kind::AutoScreen, QLatin1String("auto")},
    {OutputDestination::Kind::Window, QLatin1String("window")},
    {OutputDestination::Kind::Ndi, QLatin1String("ndi")},
    {OutputDestination::Kind::Sdi, QLatin1String("sdi")},
    {OutputDestination::Kind::VirtualCamera, QLatin1String("vcam")},
};

QVariantMap outputToMap(const ExternalOutput &output)
{
    return {{QStringLiteral("source"), output.source.key()},
            {QStringLiteral("destination"), output.destination.key()},
            {QStringLiteral("active"), output.active}};
}

// Campo ausente ou inválido fica com o padrão daquela saída.
ExternalOutput outputFromMap(const QVariantMap &map, const ExternalOutput &fallback)
{
    ExternalOutput output = fallback;
    bool ok = false;
    const OutputSource source = OutputSource::fromKey(map.value(QStringLiteral("source")).toString(), &ok);
    if (ok)
        output.source = source;
    const OutputDestination destination =
        OutputDestination::fromKey(map.value(QStringLiteral("destination")).toString(), &ok);
    if (ok)
        output.destination = destination;
    output.active = map.value(QStringLiteral("active"), fallback.active).toBool();
    return output;
}

} // namespace

QString OutputDestination::key() const
{
    if (kind == Kind::Screen)
        return ScreenPrefix + screen;
    for (const NamedDestination &named : NamedDestinations) {
        if (named.kind == kind)
            return named.key;
    }
    return QStringLiteral("auto");
}

OutputDestination OutputDestination::fromKey(const QString &key, bool *ok)
{
    if (ok)
        *ok = true;
    for (const NamedDestination &named : NamedDestinations) {
        if (key == named.key)
            return {named.kind, {}};
    }
    if (key.startsWith(ScreenPrefix) && key.size() > ScreenPrefix.size())
        return {Kind::Screen, key.mid(ScreenPrefix.size())};
    if (ok)
        *ok = false;
    return {};
}

ExternalOutputs OutputSettings::defaultOutputs()
{
    using Kind = OutputDestination::Kind;
    return {{
        {OutputSource::program(), {Kind::AutoScreen, {}}, false},
        {OutputSource::multiview(), {Kind::Window, {}}, false},
        {OutputSource::program(), {Kind::Ndi, {}}, false},
        {OutputSource::preview(), {Kind::VirtualCamera, {}}, false},
    }};
}

QVariantMap OutputSettings::toMap() const
{
    QVariantList list;
    for (const ExternalOutput &output : outputs)
        list.append(outputToMap(output));
    return {{QStringLiteral("outputs"), list}, {QStringLiteral("multiview"), multiview.toMap()}};
}

OutputSettings OutputSettings::fromMap(const QVariantMap &map)
{
    OutputSettings settings;
    const QVariantList list = map.value(QStringLiteral("outputs")).toList();
    for (int i = 0; i < ExternalOutputCount && i < list.size(); ++i)
        settings.outputs[i] = outputFromMap(list.at(i).toMap(), settings.outputs[i]);
    settings.multiview = MultiviewSettings::fromMap(map.value(QStringLiteral("multiview")).toMap());
    return settings;
}

} // namespace fourclip
