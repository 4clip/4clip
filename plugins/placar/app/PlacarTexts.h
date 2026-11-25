#pragma once

#include "Match.h"
#include "ScoreboardView.h"
#include "Sport.h"

#include <QString>

namespace fourclip::placar {

// Textos do plugin no idioma atual (contexto de tradução "Placar"), montados só no app: o domínio
// não traduz nada. Período em PeriodTexts.
namespace PlacarTexts {

// Traduz no contexto "Placar"; quem chama marca o texto com QT_TRANSLATE_NOOP("Placar", ...).
QString translated(const char *text);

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
// Só os pontos, como na linha do cartão: "SED 2 × 1 VNV" (vôlei e pênaltis com parênteses).
QString score(const ScoreboardView &view);
// Hora do dia de um instante (época em ms) no formato curto do idioma: "20:41".
QString timeOfDay(qint64 wallMs);

} // namespace PlacarTexts

} // namespace fourclip::placar
