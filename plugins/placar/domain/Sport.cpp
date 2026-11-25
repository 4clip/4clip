#include "Sport.h"

#include <array>
#include <utility>

namespace fourclip::placar::SportKeys {

namespace {

constexpr std::array<std::pair<Sport, const char *>, 5> SportTable {{
    {Sport::Football, "football"},
    {Sport::Futsal, "futsal"},
    {Sport::Volleyball, "volleyball"},
    {Sport::Basketball, "basketball"},
    {Sport::Other, "other"},
}};

} // namespace

QList<Sport> all()
{
    QList<Sport> sports;
    for (const auto &[sport, name] : SportTable)
        sports.append(sport);
    return sports;
}

QString key(Sport sport)
{
    for (const auto &[candidate, name] : SportTable) {
        if (candidate == sport)
            return QString::fromLatin1(name);
    }
    return QString::fromLatin1(SportTable.front().second);
}

std::optional<Sport> sportOf(const QString &text)
{
    for (const auto &[sport, name] : SportTable) {
        if (text == QLatin1String(name))
            return sport;
    }
    return std::nullopt;
}

QString directionKey(ClockDirection direction)
{
    return direction == ClockDirection::Up ? QStringLiteral("up") : QStringLiteral("down");
}

std::optional<ClockDirection> directionOf(const QString &text)
{
    if (text == QLatin1String("up"))
        return ClockDirection::Up;
    if (text == QLatin1String("down"))
        return ClockDirection::Down;
    return std::nullopt;
}

} // namespace fourclip::placar::SportKeys
