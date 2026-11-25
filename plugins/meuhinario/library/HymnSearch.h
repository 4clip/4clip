#pragma once

#include "MeuHinarioTypes.h"

#include <QList>
#include <QString>

namespace fourclip::meuhinario {

struct HymnFilter
{
    QString text;      // número (prefixo) ou trecho do título/letra; vazio = todos
    int hymnalId = 0;  // 0 = todos os hinários
    bool favoritesOnly = false;
};

// Busca local, sem rede, sobre os hinos do cache. Só dígitos procura pelo número ("1" acha
// 1, 10, 15, 100…); outro texto procura no título e na letra, sem acento, sem maiúsculas e
// sem pontuação. O resultado sai na ordem de repertório do Meu Hinário: hinário, posição
// (ou número, quando não há posição), número.
class HymnSearch
{
public:
    explicit HymnSearch(const QList<Hymn> &hymns);

    QList<Hymn> find(const HymnFilter &filter) const;
    qsizetype size() const { return m_entries.size(); }

    // "Ó, Graça!" → "o graca": minúsculas, sem acentos, pontuação vira espaço.
    static QString normalize(const QString &text);

private:
    struct Entry
    {
        Hymn hymn;
        QString number;
        QString name;
        QString lyric;
    };

    static bool isNumberQuery(const QString &text);
    static bool passesFilter(const Entry &entry, const HymnFilter &filter);
    static bool matchesNumber(const Entry &entry, const QString &digits);
    static bool matchesText(const Entry &entry, const QString &needle);

    QList<Entry> m_entries; // já na ordem de repertório
};

} // namespace fourclip::meuhinario
