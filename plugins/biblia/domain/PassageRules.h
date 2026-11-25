#pragma once

#include "BibleTypes.h"

#include <QList>

#include <optional>
#include <utility>

namespace fourclip::biblia {

// Regras de faixa de versículos dentro de um capítulo (a lista de registros do pacote).
namespace PassageRules {

// Porta do selectPassage do Meu Hinário (resources/js/lib/bible.ts): os registros com
// number ≥ start e end ≤ end; o primeiro tem que começar em `start`, o último terminar em `end`
// e os dois têm que ter texto. Senão (faixa inexistente, que divide um versículo combinado ou
// com borda vazia), std::nullopt — o servidor responde 422 no mesmo caso.
std::optional<QList<Verse>> select(const QList<Verse> &chapter, int start, int end);

// Encaixa uma faixa pedida pelo operador numa que `select` aceita: `start` vai para o começo
// do registro que o contém (28 → 28 em 28–29) e `end` para o fim do registro que o contém
// (28 → 29); número que cai num buraco da numeração anda para dentro da faixa. Bordas sem texto
// andam para dentro. std::nullopt se start > end ou se nada com texto sobra.
std::optional<std::pair<int, int>> snap(const QList<Verse> &chapter, int start, int end);

// O capítulo inteiro, sem os registros vazios das pontas; std::nullopt se não há texto.
std::optional<std::pair<int, int>> wholeChapter(const QList<Verse> &chapter);

} // namespace PassageRules

} // namespace fourclip::biblia
