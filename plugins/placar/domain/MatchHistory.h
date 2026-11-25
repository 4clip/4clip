#pragma once

#include "Match.h"

#include <QList>

namespace fourclip::placar {

// O que o Desfazer faz com o relógio. Keep: pontos, times, acréscimos (o relógio que está
// correndo não volta). Restore: período, zerar, ajuste do relógio (volta o relógio, parado).
enum class UndoClock { Keep, Restore };

// Fotos do jogo para o Desfazer (até 20). Quem muda o jogo grava a foto de antes (record);
// iniciar e pausar o relógio não gravam.
class MatchHistory
{
public:
    static constexpr int MaxSteps = 20;

    void record(const Match &before, UndoClock clock, qint64 nowMs);
    bool canUndo() const { return !m_steps.isEmpty(); }
    int size() const { return int(m_steps.size()); }
    bool undo(Match &match); // false: nada a desfazer
    void clear() { m_steps.clear(); }

private:
    struct Step
    {
        Match match;
        UndoClock clock = UndoClock::Keep;
        qint64 recordedAtMs = 0;
    };

    QList<Step> m_steps;
};

} // namespace fourclip::placar
