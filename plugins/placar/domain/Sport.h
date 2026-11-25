#pragma once

#include <QList>
#include <QString>

#include <optional>

namespace fourclip::placar {

// Esporte do jogo; as regras de cada um ficam em SportRules.
enum class Sport { Football, Futsal, Volleyball, Basketball, Other };

// Progressivo (0:00 para cima) ou regressivo (até 0:00).
enum class ClockDirection { Up, Down };

// Chaves de texto do estado e da API ("football", "up"…) ↔ enum.
namespace SportKeys {

QList<Sport> all(); // na ordem do formulário
QString key(Sport sport);
std::optional<Sport> sportOf(const QString &text);
QString directionKey(ClockDirection direction);
std::optional<ClockDirection> directionOf(const QString &text);

} // namespace SportKeys

} // namespace fourclip::placar
