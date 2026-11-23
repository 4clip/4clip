#pragma once

#include "Match.h"
#include "ScoreboardView.h"
#include "Sport.h"

#include <QString>

namespace take::placar {

// Textos do plugin no idioma atual (contexto de tradução "Placar"), montados só no app: o domínio
// não traduz nada. Período em PeriodTexts.
namespace PlacarTexts {

QString translated(const char *text); // QCoreApplication::translate("Placar", text)

QString sportName(Sport sport);  // "Futebol"
QString sportHint(Sport sport);  // "2 × 45 min", sob o nome no formulário
QString colorLabel(const QString &colorKey); // "Vermelho"; vazio se a chave não existe
// "Casa"/"CAS" (vermelho) e "Visitante"/"VIS" (azul).
Team defaultTeam(Side side);
// O que o formulário escolheu, com nome e sigla vazios trocados pelos padrões.
Teams withDefaults(const Teams &teams);
// Explicação sob "Tempo de jogo" no formulário ("1º tempo, intervalo, 2º tempo. …").
QString setupHint(const GameSetup &setup);

// O jogo pronto para desenhar: rótulos do período e siglas (vazias: as padrão do lado).
ScoreboardView viewOf(const Match &match, qint64 nowMs);
// Linha do cartão (nunca muda por segundo): "SED 2 × 1 VNV · 2º tempo", com " · relógio
// parado" quando o período tem relógio e ele está parado; vôlei e pênaltis com o número de dentro
// entre parênteses ("SED 1 (18) × (21) 2 VNV · 3º set").
QString status(const ScoreboardView &view);

} // namespace PlacarTexts

} // namespace take::placar
