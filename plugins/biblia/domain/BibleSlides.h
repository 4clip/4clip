#pragma once

#include "BibleTypes.h"

#include <QList>
#include <QString>
#include <QStringList>

namespace fourclip::biblia {

// Uma tela da leitura: um versículo (ou parte dele) ou, com "um versículo por tela" desligado,
// alguns versículos inteiros juntos.
struct BibleScreen
{
    QString body;       // "16 texto" (cada versículo começa com o seu número)
    QString sourceText; // só os pedaços do texto, sem números: juntos, refazem o texto original
    int firstVerse = 0; // `number` do primeiro registro
    int lastVerse = 0;  // `end` do último registro (28–29 termina em 29)
    int part = 0;       // 0-based: parte do versículo dividido
    int parts = 1;

    bool operator==(const BibleScreen &) const = default;
};

// Divisão da passagem em telas. Porta do createBibleSlides/splitBibleText do Meu Hinário
// (resources/js/lib/bible.ts): orçamento de 55 caracteres por linha × 3 linhas, corte só em
// espaço e nenhum caractere perdido. Registros sem texto não viram tela; versículo combinado
// (28–29) é um registro só e nunca é separado.
namespace BibleSlides {

inline constexpr int CharsPerLine = 55;
inline constexpr int Lines = 3;
inline constexpr int Budget = CharsPerLine * Lines;

// Telas dos versículos. `split`: versículo maior que o orçamento vira várias telas (senão fica
// inteiro numa só). `oneVerse`: um versículo por tela; desligado, junta versículos inteiros
// seguidos enquanto a soma dos textos couber no orçamento.
QList<BibleScreen> create(const QList<Verse> &verses, bool split, bool oneVerse);

// splitBibleText: pedaços de até `budget` caracteres (pontos de código, emoji conta 1). Corta no
// último espaço entre budget/2 e budget; sem espaço, no budget. Juntos, refazem `text`.
QStringList splitText(const QString &text, int budget);

} // namespace BibleSlides

} // namespace fourclip::biblia
