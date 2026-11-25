#include "RecordingSettings.h"

#include <QRegularExpression>

#include <algorithm>
#include <array>
#include <utility>

namespace fourclip {

namespace {

constexpr double KbpsToGigabytesPerHour = 3600.0 / 8.0 / 1'000'000.0;
constexpr double KbpsToMegabytesPerSecond = 1.0 / 8.0 / 1000.0;
constexpr int ProResProxyKbps = 45000;
constexpr int CounterDigits = 3;
const QLatin1String InputVariable("{input}");
const QLatin1String CounterVariable("{contador}");
const QString ProgramInputName = QStringLiteral("Program");
const QString ReplayInputName = QStringLiteral("Replay");
const QLatin1String WavExtension("wav");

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

// Destinos que um preset pode pedir (ids do CloudSettings); outro valor volta ao do computador.
const std::array<QLatin1String, 3> CloudDestinationIds{
    QLatin1String("s3"), QLatin1String("drive"), QLatin1String("none")};

QString cloudDestinationFrom(const QVariant &value)
{
    const QString id = value.toString();
    const auto found = std::find(CloudDestinationIds.cbegin(), CloudDestinationIds.cend(), id);
    return found != CloudDestinationIds.cend() ? id : QString();
}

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
    return fileName(FileNaming::program(presetName), when);
}

QString RecordingSettings::fileName(const FileNaming &naming, const QDateTime &when) const
{
    QString name = patternFor(naming);
    name.replace(QLatin1String("{data}"), when.toString(QStringLiteral("yyyy-MM-dd")));
    name.replace(QLatin1String("{hora}"), when.toString(QStringLiteral("HH-mm-ss")));
    return QStringLiteral("%1.%2").arg(name, extensionFor(naming.kind));
}

// O mesmo padrão nomeia o primeiro arquivo e as partes seguintes (feitas pela libobs): por
// isso a limpeza vale para o padrão inteiro, não só para o nome do preset. Uma "/" no
// padrão criaria subpastas só para as partes.
QString RecordingSettings::patternFor(const QString &presetName) const
{
    return patternFor(FileNaming::program(presetName));
}

// O nome do input passa pela mesma limpeza do padrão: "Câmera 1/2" não cria subpasta.
QString RecordingSettings::patternFor(const FileNaming &naming) const
{
    QString pattern = namePattern.trimmed().isEmpty() ? RecordingSettings().namePattern : namePattern;
    if (naming.isIso() && !pattern.contains(InputVariable))
        pattern += QLatin1Char('_') + InputVariable;
    if (naming.kind == FileNaming::Kind::Replay && !pattern.contains(CounterVariable))
        pattern += QLatin1Char('_') + CounterVariable;
    const QString input = naming.isIso()                            ? naming.input
                          : naming.kind == FileNaming::Kind::Replay ? ReplayInputName
                                                                    : ProgramInputName;
    pattern.replace(QLatin1String("{preset}"), naming.preset);
    pattern.replace(InputVariable, input);
    pattern.replace(CounterVariable, QStringLiteral("%1").arg(naming.counter, CounterDigits, 10, QLatin1Char('0')));
    pattern = withoutForbiddenCharacters(pattern);
    return pattern.isEmpty() ? QStringLiteral("4clip") : pattern;
}

bool RecordingSettings::usesCounter(FileNaming::Kind kind) const
{
    return kind == FileNaming::Kind::Replay || namePattern.contains(CounterVariable);
}

RecordingSettings::Codec RecordingSettings::isoCodec() const
{
    return multiCorder.isoQuality == MultiCorderSettings::IsoQuality::ProResProxy ? Codec::ProRes : codec();
}

int RecordingSettings::isoVideoKbps() const
{
    return multiCorder.isoQuality == MultiCorderSettings::IsoQuality::ProResProxy ? ProResProxyKbps : videoKbps();
}

QString RecordingSettings::isoExtension() const
{
    return isoCodec() == Codec::ProRes ? nameOf(ContainerNames, Container::Mov) : extension();
}

double RecordingSettings::isoGigabytesPerInput() const
{
    return (isoVideoKbps() + AudioKbps) * KbpsToGigabytesPerHour;
}

double RecordingSettings::wavGigabytesPerHour()
{
    return WavKbps * KbpsToGigabytesPerHour;
}

double RecordingSettings::isoGigabytesPerHour(const QSet<InputId> &audioOnly) const
{
    double total = 0.0;
    for (InputId id : multiCorder.isoInputs)
        total += audioOnly.contains(id) ? wavGigabytesPerHour() : isoGigabytesPerInput();
    return total;
}

double RecordingSettings::totalGigabytesPerHour(const QSet<InputId> &audioOnly) const
{
    return gigabytesPerHour() + isoGigabytesPerHour(audioOnly);
}

QString RecordingSettings::extensionFor(FileNaming::Kind kind) const
{
    switch (kind) {
    case FileNaming::Kind::Iso: return isoExtension();
    case FileNaming::Kind::IsoAudio: return WavExtension;
    case FileNaming::Kind::Program:
    case FileNaming::Kind::Replay: return extension();
    }
    return extension();
}

int RecordingSettings::replayMegabytes() const
{
    return qRound((videoKbps() + AudioKbps) * KbpsToMegabytesPerSecond * multiCorder.replaySeconds);
}

QVariantMap RecordingSettings::toMap() const
{
    QVariantMap map{
        {QStringLiteral("folder"), folder},
        {QStringLiteral("container"), nameOf(ContainerNames, container)},
        {QStringLiteral("quality"), nameOf(QualityNames, quality)},
        {QStringLiteral("namePattern"), namePattern},
        {QStringLiteral("split"), nameOf(SplitNames, split)},
        {QStringLiteral("splitGigabytes"), splitGigabytes},
        {QStringLiteral("splitMinutes"), splitMinutes},
        {QStringLiteral("audioMix"), audioMix},
    };
    if (!cloudDestination.isEmpty())
        map.insert(QStringLiteral("cloudDestination"), cloudDestination);
    multiCorder.writeTo(map);
    return map;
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
    const int mix = map.value(QStringLiteral("audioMix"), AudioMixes::Master).toInt();
    settings.audioMix = AudioMixes::isValid(mix) ? mix : AudioMixes::Master;
    settings.cloudDestination = cloudDestinationFrom(map.value(QStringLiteral("cloudDestination")));
    settings.multiCorder = MultiCorderSettings::fromMap(map);
    return settings;
}

} // namespace fourclip
