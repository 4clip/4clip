#include "Transition.h"

#include <algorithm>
#include <array>
#include <utility>

namespace airo {

namespace {

const QString KindKey = QStringLiteral("kind");
const QString DurationKey = QStringLiteral("durationMs");
const QString DirectionKey = QStringLiteral("wipeDirection");
const QString StingerKey = QStringLiteral("stinger");
const QString VideoKey = QStringLiteral("video");
const QString CutPointUnitKey = QStringLiteral("cutPointUnit");
const QString CutPointKey = QStringLiteral("cutPoint");
const QString AudioKey = QStringLiteral("audio");

const std::array<std::pair<TransitionKind, QLatin1String>, 5> KindNames{{
    {TransitionKind::Cut, QLatin1String("Cut")},
    {TransitionKind::Fade, QLatin1String("Fade")},
    {TransitionKind::Merge, QLatin1String("Merge")},
    {TransitionKind::Wipe, QLatin1String("Wipe")},
    {TransitionKind::Stinger, QLatin1String("Stinger")},
}};

const std::array<std::pair<WipeDirection, QLatin1String>, 4> DirectionNames{{
    {WipeDirection::Left, QLatin1String("left")},
    {WipeDirection::Right, QLatin1String("right")},
    {WipeDirection::Up, QLatin1String("up")},
    {WipeDirection::Down, QLatin1String("down")},
}};

const std::array<std::pair<CutPointUnit, QLatin1String>, 2> UnitNames{{
    {CutPointUnit::Milliseconds, QLatin1String("ms")},
    {CutPointUnit::Percent, QLatin1String("percent")},
}};

template<typename Value, std::size_t Size>
QString nameIn(const std::array<std::pair<Value, QLatin1String>, Size> &table, Value value)
{
    for (const auto &[candidate, name] : table) {
        if (candidate == value)
            return name;
    }
    return {};
}

template<typename Value, std::size_t Size>
std::optional<Value> valueIn(const std::array<std::pair<Value, QLatin1String>, Size> &table, const QString &name)
{
    for (const auto &[candidate, candidateName] : table) {
        if (name.compare(candidateName, Qt::CaseInsensitive) == 0)
            return candidate;
    }
    return std::nullopt;
}

template<typename Value, std::size_t Size>
QStringList namesIn(const std::array<std::pair<Value, QLatin1String>, Size> &table)
{
    QStringList names;
    for (const auto &entry : table)
        names.append(entry.second);
    return names;
}

} // namespace

StingerSettings StingerSettings::normalized() const
{
    StingerSettings result = *this;
    const int max = cutPointUnit == CutPointUnit::Percent ? MaxCutPointPercent : MaxCutPointMs;
    result.cutPoint = std::clamp(cutPoint, 0, max);
    return result;
}

int StingerSettings::defaultCutPoint(CutPointUnit unit)
{
    return unit == CutPointUnit::Percent ? DefaultCutPointPercent : DefaultCutPointMs;
}

QVariantMap StingerSettings::toMap() const
{
    return {
        {VideoKey, videoPath},
        {CutPointUnitKey, Transitions::cutPointUnitName(cutPointUnit)},
        {CutPointKey, cutPoint},
        {AudioKey, audioPath},
    };
}

StingerSettings StingerSettings::fromMap(const QVariantMap &map)
{
    StingerSettings stinger;
    stinger.videoPath = map.value(VideoKey).toString();
    stinger.cutPointUnit =
        Transitions::cutPointUnitFromName(map.value(CutPointUnitKey).toString()).value_or(stinger.cutPointUnit);
    stinger.cutPoint = map.value(CutPointKey, stinger.cutPoint).toInt();
    stinger.audioPath = map.value(AudioKey).toString();
    return stinger.normalized();
}

TransitionSpec TransitionSpec::cut()
{
    return of(TransitionKind::Cut, 0);
}

TransitionSpec TransitionSpec::of(TransitionKind kind, int durationMs)
{
    TransitionSpec spec;
    spec.kind = kind;
    spec.durationMs = durationMs;
    return spec.normalized();
}

TransitionSpec TransitionSpec::normalized() const
{
    TransitionSpec result = *this;
    result.durationMs = kind == TransitionKind::Cut ? 0 : std::clamp(durationMs, MinDurationMs, MaxDurationMs);
    result.stinger = stinger.normalized();
    return result;
}

QVariantMap TransitionSpec::toMap() const
{
    return {
        {KindKey, Transitions::kindName(kind)},
        {DurationKey, durationMs},
        {DirectionKey, Transitions::directionName(wipeDirection)},
        {StingerKey, stinger.toMap()},
    };
}

TransitionSpec TransitionSpec::fromMap(const QVariantMap &map)
{
    TransitionSpec spec;
    spec.kind = Transitions::kindFromName(map.value(KindKey).toString()).value_or(spec.kind);
    spec.durationMs = map.value(DurationKey, spec.durationMs).toInt();
    spec.wipeDirection = Transitions::directionFromName(map.value(DirectionKey).toString()).value_or(spec.wipeDirection);
    spec.stinger = StingerSettings::fromMap(map.value(StingerKey).toMap());
    return spec.normalized();
}

namespace Transitions {

QString kindName(TransitionKind kind)
{
    return nameIn(KindNames, kind);
}

std::optional<TransitionKind> kindFromName(const QString &name)
{
    return valueIn(KindNames, name);
}

QStringList kindNames()
{
    return namesIn(KindNames);
}

QString directionName(WipeDirection direction)
{
    return nameIn(DirectionNames, direction);
}

std::optional<WipeDirection> directionFromName(const QString &name)
{
    return valueIn(DirectionNames, name);
}

QStringList directionNames()
{
    return namesIn(DirectionNames);
}

QString cutPointUnitName(CutPointUnit unit)
{
    return nameIn(UnitNames, unit);
}

std::optional<CutPointUnit> cutPointUnitFromName(const QString &name)
{
    return valueIn(UnitNames, name);
}

QVariantMap optionalToMap(const std::optional<TransitionSpec> &spec)
{
    return spec ? spec->toMap() : QVariantMap{};
}

std::optional<TransitionSpec> optionalFromMap(const QVariantMap &map)
{
    if (map.isEmpty() || !kindFromName(map.value(KindKey).toString()))
        return std::nullopt;
    return TransitionSpec::fromMap(map);
}

} // namespace Transitions
} // namespace airo
