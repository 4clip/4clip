#pragma once

#include "Rundown.h"

#include <QList>
#include <QSet>

namespace fourclip::RundownTimeline {

constexpr qint64 MsPerMinute = 60 * 1000;
constexpr qint64 MsPerDay = qint64(Rundown::MinutesPerDay) * MsPerMinute;

// Horários previstos da programação. `startsMs`: início de cada item em ms desde a hora de
// início do roteiro. Hora marcada (do item ou, no primeiro item, do bloco) fixa o início do
// item, mesmo que o anterior acabe antes ou depois; se o anterior passa da hora, o item está em
// `lateItems` (hora do item) ou o bloco em `lateBlocks` (hora do bloco). A do item vence.
// Hora de fim do bloco fixa o início do que vem depois; se os itens do bloco passam dela, o
// bloco está em `overrunBlocks` (na hora, a programação corta para o que vem depois).
struct Plan
{
    QList<qint64> startsMs;
    QSet<RundownBlockId> lateBlocks;
    QSet<RundownItemId> lateItems;
    QSet<RundownBlockId> overrunBlocks;
};

// `durationsMs`: a duração prevista de cada item, na ordem dos itens.
Plan plan(const Rundown &rundown, const QList<int> &durationsMs);

// Horas marcadas que ficam em (fromMs, toMs], em ms desde a meia-noite. toMs < fromMs: passou
// da meia-noite. Início de bloco, fim de bloco e itens com hora marcada.
QList<RundownBlockId> dueBlocks(const Rundown &rundown, qint64 fromMs, qint64 toMs);
QList<RundownBlockId> dueBlockEnds(const Rundown &rundown, qint64 fromMs, qint64 toMs);
QList<RundownItemId> dueItems(const Rundown &rundown, qint64 fromMs, qint64 toMs);

} // namespace fourclip::RundownTimeline
