#pragma once

#include "LibraryStore.h"

#include <QHash>

namespace fourclip::meuhinario {

// Os dados dos hinos (número, título, hinário) para montar a fila do state da API sem reler o
// disco a cada tela: o LibraryStore lê todos os pacotes offline a cada pedido, e o state é
// publicado a cada seta. Guarda os hinos que o hub já carregou e, na primeira falta, lê o
// cache do disco uma vez; depois disso, falta não vai ao disco até forget() (o cache mudou).
class KnownHymns
{
public:
    explicit KnownHymns(const LibraryStore *store);

    void remember(const Hymn &hymn);
    // nullptr se o hino não está no cache deste computador.
    const Hymn *find(int hymnId);
    void forget();

private:
    const LibraryStore *m_store = nullptr;
    QHash<int, Hymn> m_hymns;
    bool m_loaded = false;
};

} // namespace fourclip::meuhinario
