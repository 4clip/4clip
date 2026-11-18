#pragma once

#include "InputId.h"

#include <QList>
#include <QString>
#include <QVariantMap>

namespace take {

// Ids de item e de bloco da programação: estáveis enquanto o preset existe (nunca a posição).
using RundownItemId = int;
using RundownBlockId = int;
constexpr RundownItemId NoRundownItem = 0;
constexpr RundownBlockId NoBlock = 0;

// Um passo do roteiro: um input com a duração prevista. Itens do mesmo bloco ficam sempre
// seguidos na lista (RundownEditor garante).
struct RundownItem
{
    RundownItemId id = NoRundownItem;
    InputId input = NoInput;
    int plannedMs = 0; // usada quando o input não tem mídia com duração conhecida
    RundownBlockId block = NoBlock;

    bool operator==(const RundownItem &) const = default;
};

// Bloco: itens seguidos com nome. "Avançar sozinho": quando a mídia de um item termina, o
// próximo item do bloco vai ao ar.
struct RundownBlock
{
    RundownBlockId id = NoBlock;
    QString name;
    bool autoAdvance = false;

    bool operator==(const RundownBlock &) const = default;
};

// Programação (roteiro do evento): a sequência planejada de inputs, em blocos com horário.
// Fica no preset. As regras de edição estão em RundownEditor.
struct Rundown
{
    static constexpr int MinutesPerDay = 24 * 60;
    static constexpr int DefaultStartMinute = 19 * 60;
    static constexpr int DefaultPlannedMs = 5 * 60 * 1000;

    int startMinute = DefaultStartMinute; // minutos desde a meia-noite
    QList<RundownItem> items;
    QList<RundownBlock> blocks;

    bool operator==(const Rundown &) const = default;

    int indexOf(RundownItemId id) const;
    const RundownItem *item(RundownItemId id) const;
    const RundownBlock *block(RundownBlockId id) const;
    RundownBlock *block(RundownBlockId id);
    // Bloco do item na posição `index`; NoBlock fora da lista.
    RundownBlockId blockAt(int index) const;
    RundownItemId nextItemId() const;
    RundownBlockId nextBlockId() const;

    QVariantMap toMap() const;
    static Rundown fromMap(const QVariantMap &map);
};

} // namespace take
