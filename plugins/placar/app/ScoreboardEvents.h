#pragma once

#include "MatchEditor.h"
#include "PluginTypes.h"
#include "ScoreboardView.h"

#include <QVariantMap>

namespace fourclip::plugin {
class PluginHost;
}

namespace fourclip::placar {

// O evento scoreboard.changed (webhooks e API do 4clip, grupo "Inputs"): a declaração no manifesto
// e a publicação quando pontos, período ou times mudam, ou ao zerar e desfazer. Iniciar e pausar
// o relógio, ajustá-lo, acréscimos, o tique, abrir o preset e a retomada não publicam.
// data: {home: "SED", away: "VNV", homePoints, awayPoints, period: "2º tempo",
//        change: "points" | "period" | "teams" | "reset" | "undo"}.
class ScoreboardEvents
{
public:
    static inline const QString Changed = QStringLiteral("scoreboard.changed");

    explicit ScoreboardEvents(plugin::PluginHost *host);

    // Para Manifest::events (textos traduzidos).
    static plugin::Event declaration();
    // "points", "period"…; vazio quando a mudança não é evento.
    static QString changeKey(Change change);
    static QVariantMap payload(const ScoreboardView &view, const QString &change);

    void publish(Change change, const ScoreboardView &view);

private:
    plugin::PluginHost *m_host = nullptr;
};

} // namespace fourclip::placar
