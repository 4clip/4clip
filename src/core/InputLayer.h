#pragma once

#include "InputId.h"
#include "Placement.h"

#include <QList>
#include <QVariantList>

namespace fourclip {

// Outro input desenhado por cima deste (aba Camadas). A ordem da lista é a ordem de
// desenho: o primeiro fica logo acima do conteúdo do próprio input.
struct InputLayer
{
    static constexpr int MaxPerInput = 10;

    InputId input = NoInput;
    Placement placement;

    bool operator==(const InputLayer &) const = default;

    // Lista de {input, placement}.
    static QVariantList toList(const QList<InputLayer> &layers);
    static QList<InputLayer> fromList(const QVariantList &list);
};

} // namespace fourclip
