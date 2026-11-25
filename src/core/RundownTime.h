#pragma once

#include <QString>

namespace fourclip::RundownTime {

// "19:30" -> minutos desde a meia-noite; -1 se inválido.
int parseClock(const QString &text);
// "4:30", "1:02:00" ou "5" (minutos) -> ms; -1 se inválido.
int parseDurationMs(const QString &text);
// ms desde a meia-noite (dá a volta no dia) -> "19:30".
QString formatClock(qint64 msSinceMidnight);
// ms -> "4:30" ou "1:02:00".
QString formatDuration(int ms);

} // namespace fourclip::RundownTime
