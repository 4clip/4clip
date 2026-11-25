#pragma once

#include "MatchTypes.h"
#include "Sport.h"

#include <QList>
#include <QString>

namespace fourclip::placar {

class Match;

struct TeamView
{
    QString name;
    QString shortName;
    QColor color;
    TeamScore score;
};

// O placar pronto para desenhar (barra, tela cheia, página), sem regras. Os textos do período
// já chegam traduzidos pelo app ("2º tempo", "2T"); o domínio não traduz nada.
struct ScoreboardView
{
    QString periodLabel; // "2º tempo"
    QString periodShort; // "2T"
    std::array<TeamView, SideCount> teams;
    qint64 clockMs = 0; // tempo mostrado no instante em que a vista foi montada
    qint64 clockAtMs = 0; // esse instante na hora do sistema (época, ms); 0: não se sabe
    bool clockVisible = false;
    bool running = false;
    ClockDirection direction = ClockDirection::Up;
    int added = 0;              // "+3"; 0: não aparece
    bool usesSets = false;      // vôlei: sets e pontos do set em duas linhas
    bool showsShootout = false; // pênaltis: "(4)" sob os pontos
    QList<SetScore> setScores;  // sets já fechados

    const TeamView &team(Side side) const { return teams.at(sideIndex(side)); }

    // Tudo do jogo menos os rótulos do período, que quem chama preenche (traduzidos).
    static ScoreboardView of(const Match &match, qint64 nowMs);
};

} // namespace fourclip::placar
