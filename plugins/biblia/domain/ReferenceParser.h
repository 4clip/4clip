#pragma once

#include "BibleTypes.h"

#include <QList>
#include <QString>

#include <optional>

namespace fourclip::biblia {

// Referência digitada pelo operador, já com o livro resolvido para o código do pacote.
struct ParsedReference
{
    QString book; // código USFM
    int chapter = 0;
    int start = 0; // 0 = capítulo inteiro (start e end ficam 0)
    int end = 0;

    bool isWholeChapter() const { return start == 0; }
    bool operator==(const ParsedReference &) const = default;
};

// Entende "Sl 23.1-3", "Jo 3:16", "1 Co 13:4–7", "Salmos 23", "salmo 23": livro, capítulo e,
// opcionalmente, versículo ou faixa (ponto ou dois-pontos; hífen, meia-risca ou travessão).
// O livro é procurado, nesta ordem: (1) igual à abreviação, ao nome ou ao código, sem diferenciar
// maiúsculas mas com acento ("Jó" é JOB e "Jo" é JHN); (2) igual sem acento e sem espaços
// ("1 co" = "1Co"), com João antes de Jó; (3) nome que começa com o texto (3 letras ou mais), o
// primeiro na ordem do pacote. Só livros do pacote; o capítulo tem que existir. Faixa entre
// capítulos ("Jo 3:16-4:2") e início maior que o fim são recusados. Se a faixa existe no
// capítulo é com PassageRules::snap.
namespace ReferenceParser {

std::optional<ParsedReference> parse(const QString &text, const QList<Book> &books);

} // namespace ReferenceParser

} // namespace fourclip::biblia
