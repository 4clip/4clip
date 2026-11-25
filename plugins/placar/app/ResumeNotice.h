#pragma once

#include "Match.h"
#include "MatchMap.h"

#include <QVariantMap>

namespace fourclip::placar {

// O que oferecer ao operador quando um preset com placar abre (docs/plugins/PLACAR.md, seção
// 6.3). O relógio sempre volta parado (MatchMap); o aviso só pergunta o que fazer:
//   Newer:   este computador tem o mesmo jogo (uid) com revisão maior que a do preset
//            ("Usar o mais novo" / "Manter o do preset");
//   Running: o relógio corria quando o jogo foi gravado, há menos de 3 h
//            ("Continuar de 67:12" / "Somar o tempo parado (+3:05)"; no regressivo,
//            "Descontar o tempo parado (−3:05)").
// Depois de Newer, quem chama pergunta Running sobre o jogo escolhido.
struct ResumeOffer
{
    enum class Kind { None, Newer, Running };

    Kind kind = Kind::None;
    QVariantMap newer;    // Newer: o `game` gravado neste computador
    SavedClock clock;     // Running: o relógio como foi gravado
    qint64 stoppedMs = 0; // Running: quanto tempo passou entre a gravação e agora
    ClockDirection direction = ClockDirection::Up; // Running: a contagem do jogo gravado
};

// Decisões puras (sobre o `game` gravado e a hora do sistema) e os textos do aviso.
namespace ResumeNotice {

inline constexpr qint64 MaxStoppedMs = 3LL * 60 * 60 * 1000; // mais que isso: nada a somar

// Ao abrir o jogo `presetGame` do preset, com `recovered` (o do recovery.json com o mesmo uid,
// ou vazio): o mais novo deste computador, senão o do relógio que corria.
ResumeOffer onOpen(const QVariantMap &presetGame, const QVariantMap &recovered, qint64 wallNowMs);
// O relógio de `game` corria quando ele foi gravado, há menos de MaxStoppedMs.
ResumeOffer runningClock(const QVariantMap &game, qint64 wallNowMs);
// Quanto mexer no relógio mostrado para pôr o tempo parado: progressivo sobe, regressivo
// desce (o Match nunca deixa abaixo de 0:00).
qint64 catchUpMs(const ResumeOffer &offer);
// Para o QML: {kind: "newer" | "running", text, primary, secondary} já traduzidos; vazio sem aviso.
QVariantMap toMap(const ResumeOffer &offer);

} // namespace ResumeNotice

} // namespace fourclip::placar
