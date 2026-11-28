#include "RundownTime.h"

#include <QStringList>
#include <QTime>

namespace fourclip::RundownTime {

namespace {

constexpr int MsPerSecond = 1000;
constexpr int SecondsPerMinute = 60;
constexpr int MinutesPerHour = 60;
constexpr qint64 MsPerDay = qint64(24) * MinutesPerHour * SecondsPerMinute * MsPerSecond;
constexpr int MaxDurationParts = 3;
constexpr int HourDigits = 2;
constexpr int MinuteDigits = 2;
constexpr int MaxClockDigits = HourDigits + MinuteDigits;

// Partes numéricas não negativas separadas por ":"; vazio se alguma não for número.
QList<int> numericParts(const QString &text)
{
    QList<int> parts;
    for (const QString &part : text.trimmed().split(QLatin1Char(':'))) {
        bool ok = false;
        const int value = part.trimmed().toInt(&ok);
        if (!ok || value < 0)
            return {};
        parts.append(value);
    }
    return parts;
}

// Hora digitada só com números: "19" é 19:00, "930" é 9:30 e "1930" é 19:30.
QString withColon(const QString &text)
{
    const QString trimmed = text.trimmed();
    if (trimmed.contains(QLatin1Char(':')) || trimmed.size() > MaxClockDigits)
        return trimmed;
    if (trimmed.size() <= HourDigits)
        return trimmed + QStringLiteral(":00");
    return trimmed.left(trimmed.size() - MinuteDigits) + QLatin1Char(':') + trimmed.right(MinuteDigits);
}

} // namespace

int parseClock(const QString &text)
{
    const QList<int> parts = numericParts(withColon(text));
    if (parts.size() != 2 || parts.at(0) >= 24 || parts.at(1) >= MinutesPerHour)
        return -1;
    return parts.at(0) * MinutesPerHour + parts.at(1);
}

int parseDurationMs(const QString &text)
{
    const QList<int> parts = numericParts(text);
    if (parts.isEmpty() || parts.size() > MaxDurationParts)
        return -1;
    for (int i = 1; i < parts.size(); ++i) {
        if (parts.at(i) >= SecondsPerMinute)
            return -1;
    }
    // Em 64 bits e limitado a 24 h: um número enorme não pode estourar e virar outra duração.
    qint64 seconds = 0;
    for (const int part : parts)
        seconds = seconds * SecondsPerMinute + part;
    if (parts.size() == 1)
        seconds *= SecondsPerMinute; // só um número: minutos
    const qint64 ms = seconds * MsPerSecond;
    return ms > MsPerDay ? -1 : int(ms);
}

QString formatClock(qint64 msSinceMidnight)
{
    const qint64 wrapped = ((msSinceMidnight % MsPerDay) + MsPerDay) % MsPerDay;
    return QTime::fromMSecsSinceStartOfDay(int(wrapped)).toString(QStringLiteral("HH:mm"));
}

QString formatDuration(int ms)
{
    const int totalSeconds = qMax(0, ms) / MsPerSecond;
    const int hours = totalSeconds / (SecondsPerMinute * MinutesPerHour);
    const int minutes = totalSeconds / SecondsPerMinute % MinutesPerHour;
    const int seconds = totalSeconds % SecondsPerMinute;
    if (hours > 0)
        return QStringLiteral("%1:%2:%3").arg(hours).arg(minutes, 2, 10, QLatin1Char('0')).arg(seconds, 2, 10, QLatin1Char('0'));
    return QStringLiteral("%1:%2").arg(minutes).arg(seconds, 2, 10, QLatin1Char('0'));
}

} // namespace fourclip::RundownTime
