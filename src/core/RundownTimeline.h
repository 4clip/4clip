#pragma once

#include "Rundown.h"

#include <QList>
#include <QSet>

namespace fourclip::RundownTimeline {

constexpr qint64 MsPerMinute = 60 * 1000;
constexpr qint64 MsPerDay = qint64(Rundown::MinutesPerDay) * MsPerMinute;

// Horários previstos da programação. `startsMs`: início de cada item em ms desde a hora de
// início do roteiro. Bloco com hora marcada começa nela, mesmo que o anterior acabe antes ou
// depois; se o anterior passa da hora marcada, o bloco está em `lateBlocks`.
struct Plan
{
    QList<qint64> startsMs;
    QSet<RundownBlockId> lateBlocks;
};

// `durationsMs`: a duração prevista de cada item, na ordem dos itens.
Plan plan(const Rundown &rundown, const QList<int> &durationsMs);

// Blocos cuja hora marcada fica em (fromMs, toMs], em ms desde a meia-noite. toMs < fromMs:
// passou da meia-noite.
QList<RundownBlockId> dueBlocks(const Rundown &rundown, qint64 fromMs, qint64 toMs);

} // namespace fourclip::RundownTimeline
