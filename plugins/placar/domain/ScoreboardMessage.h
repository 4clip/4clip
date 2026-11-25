#pragma once

#include "ScoreboardLook.h"
#include "ScoreboardView.h"

#include <QJsonObject>

namespace fourclip::placar {

// Estado do placar para a página scoreboard.html (fonte de navegador), mandado só quando algo
// muda. O relógio corre dentro da página: `clock.ms` vale no instante `clock.at` (hora do sistema,
// época em ms; a página roda no mesmo computador) e `clock.running` diz se ela deve continuar
// contando (regressivo para em 0:00 na própria página). Com `at`, a página que recarrega ou
// reconecta e recebe o último estado de novo mostra o tempo de agora, não o do envio. A
// `revision` é posta por quem publica (o servidor da página).
//
// { "type": "state", "layout": "bar", "corner": "topLeft",
//   "period": {"label": "2º tempo", "short": "2T"},
//   "clock": {"visible": true, "running": true, "direction": "up", "ms": 4032000,
//             "at": 1764531671000}, "added": 3,
//   "home": {"name", "short", "color": "#D92D20", "points", "sets", "shootout"}, "away": {…},
//   "usesSets": false, "showsShootout": false, "sets": [[25, 20], [18, 25]] }
namespace ScoreboardMessage {

QJsonObject state(const ScoreboardView &view, const ScoreboardLook &look);

} // namespace ScoreboardMessage

} // namespace fourclip::placar
