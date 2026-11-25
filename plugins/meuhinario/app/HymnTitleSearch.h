#pragma once

#include "LibraryStore.h"

#include <QVariantList>
#include <QVariantMap>

#include <optional>

namespace fourclip::meuhinario {

// A consulta Actions::Search (função HymnSearch da API do 4clip): procura no cache deste
// computador, o mesmo que HymnOpen usa (hinários offline e hinos já abertos ou na fila), sem
// internet. Sem diferenciar maiúsculas nem acentos, por trecho do título e pelo número.
// Ordem: número igual ao pedido, título que começa com o texto, título que contém o texto,
// número que começa com os dígitos; empate fica na ordem do repertório.
// O app busca enquanto a pessoa digita: o índice (título já normalizado) é montado uma vez e
// só volta ao disco quando LibraryStore::revision() muda, sem reler os pacotes a cada tecla.
class HymnTitleSearch
{
public:
    static constexpr int DefaultLimit = 20;
    static constexpr int MaxLimit = 50;

    struct Request
    {
        QString query = {};
        QString hymnal = {}; // id, nome ou título (HymnalFilter); vazio = todos
        int limit = DefaultLimit;
    };

    explicit HymnTitleSearch(const LibraryStore *store);

    // Dos parâmetros da API (texto): limit ausente ou inválido vale DefaultLimit; acima de
    // MaxLimit, MaxLimit.
    static Request requestFrom(const QVariantMap &params);
    // [{hymnal, number, title}], no máximo request.limit.
    QVariantList find(const Request &request);

private:
    struct Entry
    {
        Hymn hymn; // sem a letra: só o que a busca e o filtro de hinário leem
        QString title; // normalizado (HymnSearch::normalize)
    };

    void refresh();
    // Quão bem o hino casa (0 = melhor); -1 se não casa.
    static int rankOf(const Entry &entry, const QString &needle, int number);

    const LibraryStore *m_store = nullptr;
    QList<Entry> m_entries; // na ordem do repertório
    QList<Hymnal> m_hymnals;
    std::optional<quint64> m_revision; // a revisão do store que o índice reflete
};

} // namespace fourclip::meuhinario
