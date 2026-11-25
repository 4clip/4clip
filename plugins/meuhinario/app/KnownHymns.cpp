#include "KnownHymns.h"

namespace fourclip::meuhinario {

KnownHymns::KnownHymns(const LibraryStore *store)
    : m_store(store)
{
    Q_ASSERT(store);
}

void KnownHymns::remember(const Hymn &hymn)
{
    if (hymn.id > 0)
        m_hymns.insert(hymn.id, hymn);
}

const Hymn *KnownHymns::find(int hymnId)
{
    if (!m_hymns.contains(hymnId) && !m_loaded) {
        m_loaded = true;
        for (const Hymn &hymn : m_store->allHymns())
            m_hymns.insert(hymn.id, hymn); // fica a do disco: é a versão mais recente gravada
    }
    const auto found = m_hymns.constFind(hymnId);
    return found == m_hymns.cend() ? nullptr : &*found;
}

void KnownHymns::forget()
{
    m_hymns.clear();
    m_loaded = false;
}

} // namespace fourclip::meuhinario
