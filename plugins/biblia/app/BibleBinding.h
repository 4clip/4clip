#pragma once

#include "BibleReading.h"
#include "DisplayStyle.h"
#include "Passage.h"

#include <QList>
#include <QVariantMap>

namespace fourclip::biblia {

// O que um input Bíblia guarda no preset (PluginHost::setInputState):
//   v             versão do formato (1)
//   style         como este input mostra a leitura (DisplayStyle::toMap)
//   reading       a leitura do preset (BibleReading::toMap), repetida em cada input Bíblia
//   firstPassage  passagem escolhida no "Adicionar input", com `verse` = o versículo da prévia
//                 (só até o plugin aplicar)
//   queueAdd      passagens acrescentadas à fila no "Adicionar input" (só até o plugin aplicar)
// Estado sem `v` ou de versão mais nova: lê o que entende, o resto fica no padrão.
struct BibleBinding
{
    static constexpr int FormatVersion = 1;

    DisplayStyle style;
    QVariantMap reading; // vazio: o input ainda não guardou leitura
    Passage firstPassage;
    int firstVerse = 0; // 0: o começo da passagem
    QList<Passage> queueAdd;

    bool hasDraftAdds() const { return firstPassage.isValid() || !queueAdd.isEmpty(); }

    static BibleBinding fromState(const QVariantMap &state);
    // {v, style, reading}: firstPassage e queueAdd não voltam (já aplicados).
    QVariantMap toState(const BibleReading &current) const;
};

} // namespace fourclip::biblia
