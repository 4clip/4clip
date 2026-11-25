#pragma once

#include "LibraryStore.h"
#include "MeuHinarioClient.h"

#include <QObject>

#include <functional>

namespace fourclip::meuhinario {

// Hinos por id: primeiro o cache em disco; se não está lá, busca na API (o catálogo público
// não exige conta; com conta vêm também os hinos pessoais) e guarda
// no cache (hino aberto passa a funcionar sem internet).
class HymnSource : public QObject
{
    Q_OBJECT

public:
    HymnSource(MeuHinarioClient *client, LibraryStore *store, QObject *parent = nullptr);

    std::optional<Hymn> cached(int hymnId) const { return m_store->hymn(hymnId); }
    // Responde uma vez: com o hino, ou com nullopt se não achou (sem internet, apagado).
    void fetch(int hymnId, const QObject *context, std::function<void(std::optional<Hymn>)> done);

private:
    MeuHinarioClient *m_client = nullptr;
    LibraryStore *m_store = nullptr;
};

} // namespace fourclip::meuhinario
