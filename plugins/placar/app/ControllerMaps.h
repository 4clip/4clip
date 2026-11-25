#pragma once

#include "Match.h"
#include "ScoreboardView.h"

#include <QVariantList>
#include <QVariantMap>

#include <optional>

namespace fourclip::placar {

// O jogo em mapas e listas simples para o QML (ScoreboardController): só dados, sem regra. Os
// textos já vêm traduzidos (PlacarTexts, PeriodTexts).
namespace ControllerMaps {

// {name, short, color: "#D92D20", points, sets, shootout}
QVariantMap team(const ScoreboardView &view, Side side);
// {minMinutes, maxMinutes, bestOfOptions: [3, 5], periodOptions: [1, 2, 3, 4]} (GameSetup)
QVariantMap setupLimits();
// {periodMinutes, direction, bestOf, periods}: os campos que o esporte mostra.
QVariantMap setupFields(Sport sport);
// [{index, label, extra}] de todos os períodos do esporte (extra: prorrogação e pênaltis).
QVariantList periods(const Match &match);
// [[25, 20], [18, 25]]
QVariantList setScores(const QList<SetScore> &sets);
// [{key, label, hint}] na ordem do formulário.
QVariantList sportOptions();
// [{key, color, label}] das 12 cores fixas.
QVariantList teamColors();
QVariantList pointButtons(const SportRules &rules);
// O que o formulário mostra: {hasMatch, home: {name, short, color}, away: {…}}; sem jogo
// (nullopt), os times padrão.
QVariantMap draftInfo(const std::optional<ScoreboardView> &game);

} // namespace ControllerMaps

} // namespace fourclip::placar
