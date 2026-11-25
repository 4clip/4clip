#include "HymnSource.h"

namespace fourclip::meuhinario {

HymnSource::HymnSource(MeuHinarioClient *client, LibraryStore *store, QObject *parent)
    : QObject(parent)
    , m_client(client)
    , m_store(store)
{
}

void HymnSource::fetch(int hymnId, const QObject *context, std::function<void(std::optional<Hymn>)> done)
{
    if (const std::optional<Hymn> hymn = m_store->hymn(hymnId)) {
        done(hymn);
        return;
    }
    m_client->hymn(hymnId, context, [this, done](const ApiResult<Hymn> &result) {
        if (!result.ok()) {
            done(std::nullopt);
            return;
        }
        m_store->upsertHymn(result.value);
        done(result.value);
    });
}

} // namespace fourclip::meuhinario
