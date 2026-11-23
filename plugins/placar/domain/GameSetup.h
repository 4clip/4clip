#pragma once

#include "Sport.h"

#include <QVariantMap>

namespace take::placar {

// O que o formulário (e a aba) escolhe para o jogo; vai no preset. Valores fora dos limites
// voltam ao padrão do esporte (SportRules::defaultsFor) em normalized() e fromMap().
struct GameSetup
{
    static constexpr int MinPeriodMinutes = 1;
    static constexpr int MaxPeriodMinutes = 90;
    static constexpr int MinPeriods = 1; // só "Outro"
    static constexpr int MaxPeriods = 4;

    Sport sport = Sport::Football;
    int periodMinutes = 45; // duração de cada período regular
    ClockDirection direction = ClockDirection::Up;
    int bestOf = 5;  // vôlei: 3 ou 5
    int periods = 2; // só "Outro"

    GameSetup normalized() const;
    QVariantMap toMap() const;
    static GameSetup fromMap(const QVariantMap &map);

    bool operator==(const GameSetup &) const = default;
};

} // namespace take::placar
