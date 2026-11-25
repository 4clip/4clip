#pragma once

#include "GameSetup.h"

#include <QList>
#include <QString>

namespace fourclip::placar {

// Regular: tempo, quarto, set, período. Break: intervalo. Extra: prorrogação. Shootout: pênaltis.
enum class PeriodKind { Regular, Break, Extra, Shootout, End };

inline constexpr qint64 MinuteMs = 60 * 1000;

struct Period
{
    PeriodKind kind = PeriodKind::Regular;
    int number = 1;      // 1º tempo, 2º quarto, 3º set; prorrogação 1/2
    qint64 lengthMs = 0; // 0: sem relógio (intervalo, set, pênaltis, fim)
    qint64 startMs = 0;  // relógio progressivo acumulado: o 2º tempo começa em 45:00

    bool hasClock() const { return lengthMs > 0; }
    // Prorrogação e pênaltis: só entram por escolha ("Ir para"), nunca pelo "Próximo período".
    bool isOptional() const { return kind == PeriodKind::Extra || kind == PeriodKind::Shootout; }

    bool operator==(const Period &) const = default;
};

// Chave de texto do tipo de período ("regular", "break", "extra", "shootout", "end").
QString periodKindKey(PeriodKind kind);

// O que vale em cada esporte. Padrões e extras em docs/plugins/PLACAR.md ("Esporte e regras").
struct SportRules
{
    QList<Period> periods;   // em ordem; extras e pênaltis no fim, antes de End
    QList<int> pointButtons; // {1} ou {1, 2, 3} (basquete)
    bool hasClock = true;    // vôlei: false
    bool usesSets = false;   // vôlei
    bool allowsAddedTime = false; // só relógio progressivo

    static SportRules of(const GameSetup &setup);
    static GameSetup defaultsFor(Sport sport);
};

} // namespace fourclip::placar
