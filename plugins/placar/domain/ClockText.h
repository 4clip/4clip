#pragma once

#include <QString>

#include <optional>

namespace fourclip::placar {

// Texto do relógio: sempre m:ss, minutos sem zero à esquerda e sem limite ("0:07", "9:05",
// "45:00", "102:13"). Segundos truncados: o relógio só vira quando o segundo fecha.
namespace ClockText {

QString of(qint64 ms);
// "32:10" (m:ss) ou "1930" (segundos) → ms; std::nullopt se não for nenhum dos dois.
std::optional<qint64> parse(const QString &text);

} // namespace ClockText

} // namespace fourclip::placar
