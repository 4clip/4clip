#include "ClockText.h"

#include <QRegularExpression>

namespace fourclip::placar::ClockText {

namespace {

constexpr qint64 SecondMs = 1000;
constexpr qint64 SecondsPerMinute = 60;

std::optional<qint64> digits(const QString &text)
{
    bool ok = false;
    const qint64 value = text.toLongLong(&ok);
    return ok && value >= 0 ? std::optional<qint64>(value) : std::nullopt;
}

} // namespace

QString of(qint64 ms)
{
    const qint64 seconds = qMax<qint64>(0, ms) / SecondMs;
    return QStringLiteral("%1:%2")
        .arg(seconds / SecondsPerMinute)
        .arg(seconds % SecondsPerMinute, 2, 10, QLatin1Char('0'));
}

std::optional<qint64> parse(const QString &text)
{
    static const QRegularExpression Pattern(QStringLiteral("^(\\d{1,4})(?::(\\d{2}))?$"));
    const QRegularExpressionMatch match = Pattern.match(text.trimmed());
    if (!match.hasMatch())
        return std::nullopt;
    const std::optional<qint64> first = digits(match.captured(1));
    if (!match.hasCaptured(2))
        return first ? std::optional<qint64>(*first * SecondMs) : std::nullopt;
    const std::optional<qint64> seconds = digits(match.captured(2));
    if (!first || !seconds || *seconds >= SecondsPerMinute)
        return std::nullopt;
    return (*first * SecondsPerMinute + *seconds) * SecondMs;
}

} // namespace fourclip::placar::ClockText
