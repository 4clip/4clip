#pragma once

#include "BibleBinding.h"
#include "BibleReading.h"
#include "InputId.h"
#include "PluginTypes.h"

#include <QHash>
#include <QList>

#include <optional>

namespace fourclip::biblia {

// Os inputs Bíblia do preset na ordem da grade e o que cada um guardou (BibleBinding). Classe
// de valor, sem host: o ReadingHub passa os inputs e grava o estado.
class ReadingBindings
{
public:
    // Refaz a partir dos inputs do host; devolve os que saíram.
    QList<InputId> reset(const QList<plugin::InputRef> &refs);

    const QList<InputId> &order() const { return m_order; }
    bool contains(InputId input) const { return m_bindings.contains(input); }
    bool isEmpty() const { return m_order.isEmpty(); }
    InputId first() const { return m_order.value(0, NoInput); }
    BibleBinding binding(InputId input) const { return m_bindings.value(input); }
    DisplayStyle styleOf(InputId input) const { return m_bindings.value(input).style; }
    void setStyle(InputId input, const DisplayStyle &style);

    // A leitura guardada no primeiro input (na ordem da grade) que tem uma; nullopt se nenhum.
    std::optional<BibleReading> savedReading() const;
    // Aplica, uma vez, o que o "Adicionar input" pediu (queueAdd na fila, firstPassage aberta e
    // visível no versículo escolhido) e apaga dos vínculos. true se algo foi aplicado.
    bool applyDraftAdds(BibleReading &reading);
    // O input Bíblia de uma ação (plugincommon::targetInput): o pedido (se é Bíblia); sem input,
    // o primeiro de `onAir` que é Bíblia, senão o primeiro da grade. NoInput se não há nenhum.
    InputId targetOf(InputId input, const QList<InputId> &onAir) const;

private:
    QList<InputId> m_order;
    QHash<InputId, BibleBinding> m_bindings;
};

} // namespace fourclip::biblia
