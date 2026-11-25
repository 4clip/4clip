#pragma once

#include <QString>

namespace fourclip::biblia {

// Como a referência aparece na tela, no estado e nos webhooks: o formato do Meu Hinário, com
// dois-pontos e meia-risca ("Salmos 23:1–3"). Não passa por tradução: nomes de livros vêm do
// pacote e o formato é o mesmo do servidor.
namespace ReferenceFormat {

// "Salmos 23:1", "Salmos 23:1–3", "4 Macabeus 8:28–29"; start ≤ 0 = capítulo inteiro ("Salmos 23").
QString full(const QString &bookName, int chapter, int start, int end);
// "Salmos 23:1 · BPM"; sigla vazia devolve a referência como veio.
QString withVersion(const QString &reference, const QString &abbreviation);
// "Sl 23:1–3": a referência curta da fila e dos botões.
QString compact(const QString &abbreviation, int chapter, int start, int end);

} // namespace ReferenceFormat

} // namespace fourclip::biblia
