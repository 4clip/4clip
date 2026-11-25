#include "MediaTime.h"

#include <algorithm>

namespace fourclip::MediaTime {

namespace {
constexpr int MsPerSecond = 1000;
constexpr int SecondsPerMinute = 60;
constexpr int SecondsPerHour = 3600;

QString twoDigits(int value)
{
    return QString::number(value).rightJustified(2, QLatin1Char('0'));
}
} // namespace

QString format(int ms)
{
    const int total = std::max(ms, 0) / MsPerSecond;
    const int hours = total / SecondsPerHour;
    const int minutes = (total % SecondsPerHour) / SecondsPerMinute;
    const int seconds = total % SecondsPerMinute;
    if (hours > 0)
        return QStringLiteral("%1:%2:%3").arg(hours).arg(twoDigits(minutes), twoDigits(seconds));
    return QStringLiteral("%1:%2").arg(minutes).arg(twoDigits(seconds));
}

} // namespace fourclip::MediaTime
