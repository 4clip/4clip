#pragma once

#include "Rundown.h"

#include <QList>

namespace fourclip {

// Itens marcados na programação (para agrupar, desagrupar e apagar), como numa lista do
// sistema: clique escolhe um, Cmd/Ctrl-clique liga e desliga, Shift-clique estende do último
// clicado até o item. É estado de tela, não vai para o preset.
class RundownSelection
{
public:
    enum class Mode { Replace, Toggle, Extend };

    // `order`: ids na ordem da programação. Devolve se a seleção mudou.
    bool click(RundownItemId id, Mode mode, const QList<RundownItemId> &order);
    bool clear();
    // Tira ids que não existem mais.
    bool keepOnly(const QList<RundownItemId> &order);

    const QList<RundownItemId> &ids() const { return m_ids; }
    bool contains(RundownItemId id) const { return m_ids.contains(id); }

private:
    QList<RundownItemId> range(RundownItemId to, const QList<RundownItemId> &order) const;

    QList<RundownItemId> m_ids;
    RundownItemId m_anchor = NoRundownItem;
};

} // namespace fourclip
