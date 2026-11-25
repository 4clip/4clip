#pragma once

#include "BiblePackage.h"

#include <QList>
#include <QString>

namespace fourclip::biblia {

struct VerseHit
{
    QString book; // código USFM
    int chapter = 0;
    int number = 0;
    int end = 0;

    bool operator==(const VerseHit &) const = default;
};

struct SearchPage
{
    QList<VerseHit> hits;
    bool hasMore = false; // havia mais resultados que o limite
};

// Busca por palavra no texto de uma versão, sem rede, sem acento e sem maiúsculas (a mesma
// normalização da busca do Meu Hinário, SearchText::normalize). Só procura no texto: referências
// vão pelo ReferenceParser. Resultado na ordem do pacote (livro, capítulo, versículo); registros
// sem texto ficam de fora. Montar o índice custa (a versão inteira): faça fora da thread da
// interface (LoadedVersions).
class VerseSearch
{
public:
    static constexpr int MaxResults = 100;

    VerseSearch() = default;
    explicit VerseSearch(const BiblePackage &package);

    // Texto vazio (depois de normalizar): página vazia.
    SearchPage find(const QString &text, int limit = MaxResults) const;
    qsizetype size() const { return m_entries.size(); }

private:
    struct Entry
    {
        VerseHit hit;
        QString text; // já normalizado
    };

    QList<Entry> m_entries;
};

} // namespace fourclip::biblia
