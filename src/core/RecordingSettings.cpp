#include "RecordingSettings.h"

#include <QRegularExpression>

#include <array>
#include <utility>

namespace take {

namespace {

constexpr double KbpsToGigabytesPerHour = 3600.0 / 8.0 / 1'000'000.0;
constexpr int ProResProxyKbps = 45000;

template<typename Value, std::size_t Size>
using Names = std::array<std::pair<Value, QLatin1String>, Size>;

const Names<RecordingSettings::Container, 2> ContainerNames{{
    {RecordingSettings::Container::Mp4, QLatin1String("mp4")},
    {RecordingSettings::Container::Mov, QLatin1String("mov")},
}};

const Names<RecordingSettings::Quality, 4> QualityNames{{
    {RecordingSettings::Quality::High, QLatin1String("high")},
    {RecordingSettings::Quality::Economy, QLatin1String("economy")},
    {RecordingSettings::Quality::Hevc, QLatin1String("hevc")},
    {RecordingSettings::Quality::Edit, QLatin1String("edit")},
}};

const Names<RecordingSettings::Split, 3> SplitNames{{
    {RecordingSettings::Split::None, QLatin1String("none")},
    {RecordingSettings::Split::BySize, QLatin1String("size")},
    {RecordingSettings::Split::ByTime, QLatin1String("time")},
}};

template<typename Value, std::size_t Size>
QString nameOf(const Names<Value, Size> &names, Value value)
{
    for (const auto &[candidate, name] : names) {
        if (candidate == value)
            return name;
    }
    return {};
}

template<typename Value, std::size_t Size>
Value valueOf(const Names<Value, Size> &names, const QVariant &name, Value fallback)
{
    for (const auto &[candidate, candidateName] : names) {
        if (candidateName == name.toString())
            return candidate;
    }
    return fallback;
}

QString withoutForbiddenCharacters(QString name)
{
    static const QRegularExpression forbidden(QStringLiteral("[\\\\/:*?\"<>|]"));
    return name.replace(forbidden, QStringLiteral(" ")).simplified();
}

} // namespace

RecordingSettings::Codec RecordingSettings::codec() const
{
    switch (quality) {
    case Quality::High:
    case Quality::Economy: return Codec::H264;
    case Quality::Hevc: return Codec::Hevc;
    case Quality::Edit: return Codec::ProRes;
    }
    return Codec::H264;
}

int RecordingSettings::videoKbps() const
{
    switch (quality) {
    case Quality::High: return 12000;
    case Quality::Economy: return 6000;
    case Quality::Hevc: return 8000;
    case Quality::Edit: return ProResProxyKbps;
    }
    return 12000;
}

RecordingSettings::Container RecordingSettings::effectiveContainer() const
{
    return codec() == Codec::ProRes ? Container::Mov : container;
}

QString RecordingSettings::extension() const
{
    return nameOf(ContainerNames, effectiveContainer());
}

double RecordingSettings::gigabytesPerHour() const
{
    return (videoKbps() + AudioKbps) * KbpsToGigabytesPerHour;
}

QString RecordingSettings::fileName(const QString &presetName, const QDateTime &when) const
{
    QString name = patternFor(presetName);
    name.replace(QLatin1String("{data}"), when.toString(QStringLiteral("yyyy-MM-dd")));
    name.replace(QLatin1String("{hora}"), when.toString(QStringLiteral("HH-mm-ss")));
    return QStringLiteral("%1.%2").arg(name, extension());
}

// O mesmo padrão nomeia o primeiro arquivo e as partes seguintes (feitas pela libobs): por
// isso a limpeza vale para o padrão inteiro, não só para o nome do preset. Uma "/" no
// padrão criaria subpastas só para as partes.
QString RecordingSettings::patternFor(const QString &presetName) const
{
    QString pattern = namePattern.trimmed().isEmpty() ? RecordingSettings().namePattern : namePattern;
    pattern.replace(QLatin1String("{preset}"), presetName);
    pattern = withoutForbiddenCharacters(pattern);
    return pattern.isEmpty() ? QStringLiteral("Take") : pattern;
}

QVariantMap RecordingSettings::toMap() const
{
    return {
        {QStringLiteral("folder"), folder},
        {QStringLiteral("container"), nameOf(ContainerNames, container)},
        {QStringLiteral("quality"), nameOf(QualityNames, quality)},
        {QStringLiteral("namePattern"), namePattern},
        {QStringLiteral("split"), nameOf(SplitNames, split)},
        {QStringLiteral("splitGigabytes"), splitGigabytes},
        {QStringLiteral("splitMinutes"), splitMinutes},
    };
}

RecordingSettings RecordingSettings::fromMap(const QVariantMap &map)
{
    RecordingSettings settings;
    settings.folder = map.value(QStringLiteral("folder")).toString();
    settings.container = valueOf(ContainerNames, map.value(QStringLiteral("container")), settings.container);
    settings.quality = valueOf(QualityNames, map.value(QStringLiteral("quality")), settings.quality);
    settings.namePattern = map.value(QStringLiteral("namePattern"), settings.namePattern).toString();
    settings.split = valueOf(SplitNames, map.value(QStringLiteral("split")), settings.split);
    settings.splitGigabytes = map.value(QStringLiteral("splitGigabytes"), settings.splitGigabytes).toInt();
    settings.splitMinutes = map.value(QStringLiteral("splitMinutes"), settings.splitMinutes).toInt();
    return settings;
}

} // namespace take
