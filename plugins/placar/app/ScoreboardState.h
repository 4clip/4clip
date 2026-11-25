#pragma once

#include "InputId.h"
#include "Match.h"
#include "ScoreboardView.h"

#include <QVariantMap>

namespace fourclip::placar {

// O estado público do placar no "state" da API do 4clip (PluginHost::publishState, chave
// "scoreboard"), publicado a cada mudança do jogo (nunca por segundo):
// {input, match, sport, period: {index, kind, label, short}, clock: {visible, running, direction,
// ms, at}, added, home: {name, short, color, points, sets, shootout}, away, sets, revision}.
// `period.index` começa em 0 (a ação placar.setPeriod conta de 1); `clock.ms` vale no instante
// `clock.at` (época em ms): o cliente soma o tempo passado se `running`. Sem input Placar o mapa
// fica vazio (tira a chave). Formato em docs/API.md.
namespace ScoreboardState {

inline const QString Key = QStringLiteral("scoreboard");

struct Source
{
    InputId input = NoInput;
    const Match *match = nullptr;
    const ScoreboardView *view = nullptr; // do mesmo instante que `wallMs`
    qint64 wallMs = 0;
};

QVariantMap of(const Source &source);

} // namespace ScoreboardState

} // namespace fourclip::placar
