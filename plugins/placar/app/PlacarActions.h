#pragma once

#include <QString>

// Ids das ações do plugin Placar (contrato público: vão em atalhos, gatilhos e na API do 4clip).
// Rótulos e ícones em PlacarPlugin::registerActions; o que cada uma faz em MatchCommands.
// Nenhuma é nextAction/previousAction do tipo: as setas → / ← não mexem no placar.
namespace fourclip::placar::Actions {

inline const QString HomePlus = QStringLiteral("placar.homePlus");
inline const QString AwayPlus = QStringLiteral("placar.awayPlus");
inline const QString HomeMinus = QStringLiteral("placar.homeMinus");
inline const QString AwayMinus = QStringLiteral("placar.awayMinus");
// Basquete; nos outros esportes valem como +2 e +3 também.
inline const QString HomePlus2 = QStringLiteral("placar.homePlus2");
inline const QString HomePlus3 = QStringLiteral("placar.homePlus3");
inline const QString AwayPlus2 = QStringLiteral("placar.awayPlus2");
inline const QString AwayPlus3 = QStringLiteral("placar.awayPlus3");
inline const QString ClockToggle = QStringLiteral("placar.clockToggle");
inline const QString ClockStart = QStringLiteral("placar.clockStart");
inline const QString ClockPause = QStringLiteral("placar.clockPause");
inline const QString NextPeriod = QStringLiteral("placar.nextPeriod");
inline const QString PreviousPeriod = QStringLiteral("placar.previousPeriod");
inline const QString AddedPlus = QStringLiteral("placar.addedPlus");
inline const QString AddedMinus = QStringLiteral("placar.addedMinus");
inline const QString Undo = QStringLiteral("placar.undo");
// Sem confirmação por atalho (atalho não tem diálogo); o Desfazer volta tudo.
inline const QString Reset = QStringLiteral("placar.reset");
// Abre a janela Placar (só na frente do computador: não vai à API nem ao celular).
inline const QString OpenWindow = QStringLiteral("placar.openWindow");

// Com parâmetros (só pela API do 4clip; atalhos e gatilhos não mandam parâmetros):
// pontos do time `team` ("home"/"away") no período atual (set, pênaltis) = `value`.
inline const QString SetScore = QStringLiteral("placar.setScore");
// relógio como mostrado: `value` "32:10" ou segundos ("1930").
inline const QString SetClock = QStringLiteral("placar.setClock");
// vai para o período `value` (1 = o primeiro da lista, prorrogação e pênaltis inclusos).
inline const QString SetPeriod = QStringLiteral("placar.setPeriod");
// acréscimos `value` em minutos (0–30; só com relógio progressivo).
inline const QString SetAdded = QStringLiteral("placar.setAdded");

// Nomes dos parâmetros.
inline const QString TeamParam = QStringLiteral("team");
inline const QString ValueParam = QStringLiteral("value");

} // namespace fourclip::placar::Actions
