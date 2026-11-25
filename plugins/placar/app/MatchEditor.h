#pragma once

#include "ClockSource.h"
#include "Match.h"
#include "MatchHistory.h"

namespace fourclip::placar {

// O que uma operação mudou no jogo (None: nada). Decide o que o hub faz depois: todas gravam o
// estado e redesenham; Points, Period, TeamData, Reset e Undo também publicam scoreboard.changed.
// Resume: o operador escolheu o placar mais novo gravado neste computador (retomada); não é evento.
enum class Change { None, Points, Period, ClockRun, ClockSet, Added, TeamData, Reset, Undo, Resume };

// O jogo do preset com o Desfazer: cada operação lê a hora (ClockSource), grava a foto de antes
// no MatchHistory quando muda algo (iniciar e pausar o relógio não gravam) e diz o que mudou.
// A API é larga porque espelha as operações do Match (pontos, relógio, período, times); cada
// método só escolhe o tipo de foto e o Change.
class MatchEditor
{
public:
    explicit MatchEditor(ClockSource clock);

    const Match &match() const { return m_match; }
    bool canUndo() const { return m_history.canUndo(); }
    qint64 nowMs() const { return m_clock.monotonicMs(); }
    qint64 wallMs() const { return m_clock.wallMs(); }
    // Outro jogo (preset aberto, jogo novo): o Desfazer começa vazio.
    void load(const Match &game);
    void setRevision(qint64 revision) { m_match.setRevision(revision); }

    Change addPoints(Side side, int delta);
    Change setPoints(Side side, int value);
    Change toggleClock();
    Change startClock();
    Change pauseClock();
    Change setClock(qint64 displayedMs);
    Change adjustClock(qint64 deltaMs);
    Change addAdded(int delta);
    Change setAdded(int minutes);
    Change nextPeriod();
    Change previousPeriod();
    Change goToPeriod(int index);
    Change setTeam(Side side, const Team &team);
    Change changeSetup(const GameSetup &setup); // outro esporte ou tempo: zera o jogo; o mesmo: None
    Change reset();
    Change undo();
    // Regressivo que chegou a 0:00 parou (o hub chama a cada tique); sem foto.
    Change settle();

private:
    template<typename Operation>
    Change edit(Change change, UndoClock clock, Operation operation);

    ClockSource m_clock;
    Match m_match;
    MatchHistory m_history;
};

} // namespace fourclip::placar
