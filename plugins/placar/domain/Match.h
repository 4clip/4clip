#pragma once

#include "GameSetup.h"
#include "MatchClock.h"
#include "MatchTypes.h"
#include "SportRules.h"

#include <QList>
#include <QString>
#include <QVariantMap>

namespace fourclip::placar {

// Um jogo: times, pontos, período, relógio e acréscimos, com as regras do esporte.
// Valor (copiável) sem QObject; o relógio recebe `nowMs` de quem chama. As operações devolvem
// false quando não mudam nada (comando inválido no momento), sem mexer no estado.
// A API passa das ~12 operações de referência porque é o agregado do jogo inteiro (pontos,
// relógio, período); a navegação de períodos fica em MatchPeriods e a serialização em MatchMap.
class Match
{
public:
    static constexpr int MaxAddedMinutes = 30;
    static constexpr int MaxPoints = 9999; // pontos, sets e pênaltis de um time (o preset lê até aqui)

    explicit Match(GameSetup setup = {}, Teams teams = {});

    // Pontos: no período de pênaltis vão para `shootout`; com sets, para os pontos do set.
    bool addPoints(Side side, int delta); // false: ficaria fora de 0–MaxPoints, delta 0 ou Fim de jogo
    bool setPoints(Side side, int value);
    bool canChangePoints() const { return !isOver(); }
    bool canRemovePoint(Side side) const { return canChangePoints() && pointsInPlay(side) > 0; }
    bool nextPeriod();     // vôlei: fecha o set dando-o a quem tem mais pontos (empate: false)
    bool previousPeriod(); // vôlei: reabre o último set fechado
    // O que nextPeriod / previousPeriod fariam agora (a tela desliga › e ‹ com isso).
    bool canGoNext() const;
    bool canGoBack() const;
    bool goToPeriod(int index); // "Ir para": qualquer período, extras inclusos
    bool toggleClock(qint64 nowMs); // false sem relógio no período
    bool startClock(qint64 nowMs);
    bool pauseClock(qint64 nowMs);
    // "32:10" como mostrado; false fora do período (progressivo: antes do começo dele, como 40:00
    // no 2º tempo; regressivo: acima da duração dele).
    bool setClock(qint64 displayedMs, qint64 nowMs);
    bool adjustClock(qint64 deltaMs, qint64 nowMs);  // sobre o mostrado; para nos limites do período
    bool addAddedMinutes(int delta);  // 0–30; só com relógio progressivo no período
    bool setAddedMinutes(int minutes);
    bool setTeam(Side side, const Team &team); // sigla em maiúsculas, até 4 letras
    bool changeSetup(const GameSetup &setup);  // outro esporte/tempo: zera o jogo; o mesmo: false
    void reset(); // 0 × 0, primeiro período, relógio no começo, sem acréscimos; times ficam
    // Relógio regressivo que chegou a 0:00 para sozinho; o app chama a cada tique.
    bool settle(qint64 nowMs); // true se parou agora

    // Para o desfazer e a retomada; a revisão é contada por quem grava (o hub).
    void replaceClock(const MatchClock &clock) { m_clock = clock; }
    void setRevision(qint64 revision) { m_revision = revision; }

    const GameSetup &setup() const { return m_setup; }
    const SportRules &rules() const { return m_rules; }
    const Team &team(Side side) const { return m_teams.at(sideIndex(side)); }
    const TeamScore &score(Side side) const { return m_scores.at(sideIndex(side)); }
    int periodIndex() const { return m_periodIndex; }
    Period period() const { return m_rules.periods.value(m_periodIndex); }
    bool periodHasClock() const { return m_rules.hasClock && period().hasClock(); }
    bool allowsAddedTimeNow() const { return m_rules.allowsAddedTime && periodHasClock(); }
    bool isOver() const { return period().kind == PeriodKind::End; }
    // O número que +1/−1 mexem agora: os pênaltis no período de pênaltis, senão os pontos (do set).
    int pointsInPlay(Side side) const;
    // O jogo já começou: algum ponto, set ou pênalti, depois do 1º período, com acréscimos ou
    // com o relógio já andado. Mudar o esporte depois disso pede confirmação (a tela pergunta).
    bool hasStarted(qint64 nowMs) const;
    const MatchClock &clock() const { return m_clock; }
    qint64 clockDisplayMs(qint64 nowMs) const;
    int addedMinutes() const { return m_added; }
    const QList<SetScore> &setScores() const { return m_setScores; }
    const QString &uid() const { return m_uid; }
    qint64 revision() const { return m_revision; }

    // Formato do preset (MatchMap).
    QVariantMap toMap(qint64 nowMs, qint64 wallMs) const;
    static Match fromMap(const QVariantMap &map);

private:
    friend class MatchMap;

    int &pointsOf(Side side);
    void enterPeriod(int index);
    bool closeSet();
    bool reopenSet();
    static Team normalizedTeam(const Team &team, Side side);

    QString m_uid;
    qint64 m_revision = 0;
    GameSetup m_setup;
    SportRules m_rules;
    Teams m_teams;
    std::array<TeamScore, SideCount> m_scores {};
    QList<SetScore> m_setScores;
    int m_periodIndex = 0;
    MatchClock m_clock;
    int m_added = 0;
};

} // namespace fourclip::placar
