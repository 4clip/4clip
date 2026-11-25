#pragma once

#include "Sport.h"

#include <QVariantMap>

namespace fourclip::placar {

// O que o formulário (e a aba) escolhe para o jogo; vai no preset. Valores fora dos limites
// voltam ao padrão do esporte (SportRules::defaultsFor) em normalized() e fromMap().
struct GameSetup
{
    static constexpr int MinPeriodMinutes = 1;
    static constexpr int MaxPeriodMinutes = 90;
    static constexpr int MinPeriods = 1; // só "Outro"
    static constexpr int MaxPeriods = 4;
    static constexpr int ShortBestOf = 3; // vôlei: melhor de 3 sets
    static constexpr int LongBestOf = 5;  // vôlei: melhor de 5 sets

    // Os campos que o formulário e a aba mostram para cada esporte.
    struct Fields
    {
        bool periodMinutes = true; // duração de cada período (sem sets)
        bool direction = true;     // contagem progressiva ou regressiva (sem sets)
        bool bestOf = false;       // melhor de 3 ou 5 sets (vôlei)
        bool periods = false;      // quantos períodos (só "Outro")
    };

    Sport sport = Sport::Football;
    int periodMinutes = 45; // duração de cada período regular
    ClockDirection direction = ClockDirection::Up;
    int bestOf = LongBestOf; // vôlei: ShortBestOf ou LongBestOf
    int periods = 2; // só "Outro"

    static Fields fieldsFor(Sport sport);
    static bool isValidBestOf(int sets) { return sets == ShortBestOf || sets == LongBestOf; }

    GameSetup normalized() const;
    QVariantMap toMap() const;
    static GameSetup fromMap(const QVariantMap &map);

    bool operator==(const GameSetup &) const = default;
};

} // namespace fourclip::placar
