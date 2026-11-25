#include "WebhookTimes.h"

#include <QCoreApplication>
#include <QLocale>

namespace fourclip::WebhookTimes {

namespace {

constexpr int DaysInWeek = 7;

QString hourMinute(const QDateTime &when)
{
    return when.toString(QStringLiteral("HH:mm"));
}

} // namespace

QString shortWhen(const QDateTime &when, const QDateTime &now)
{
    if (!when.isValid())
        return {};
    const qint64 days = when.toLocalTime().date().daysTo(now.toLocalTime().date());
    if (days == 0)
        return QCoreApplication::translate("WebhookTimes", "Hoje %1").arg(hourMinute(when));
    if (days == 1)
        return QCoreApplication::translate("WebhookTimes", "Ontem %1").arg(hourMinute(when));
    if (days > 1 && days < DaysInWeek)
        return QStringLiteral("%1 %2").arg(
            QLocale().dayName(when.date().dayOfWeek(), QLocale::ShortFormat), hourMinute(when));
    return QStringLiteral("%1 %2").arg(when.toString(QStringLiteral("dd/MM")), hourMinute(when));
}

QString deliveryWhen(const QDateTime &when, const QDateTime &now)
{
    if (when.isValid() && when.toLocalTime().date() == now.toLocalTime().date())
        return when.toString(QStringLiteral("HH:mm:ss"));
    return shortWhen(when, now);
}

} // namespace fourclip::WebhookTimes
