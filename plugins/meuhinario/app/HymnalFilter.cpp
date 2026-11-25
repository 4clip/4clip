#include "HymnalFilter.h"

namespace fourclip::meuhinario {

HymnalFilter::HymnalFilter(const QString &asked, const QList<Hymnal> &hymnals)
    : m_asked(asked.trimmed())
{
    bool isId = false;
    const int id = m_asked.toInt(&isId);
    if (isId) {
        m_ids.append(id);
        return;
    }
    for (const Hymnal &each : hymnals) {
        if (each.name.compare(m_asked, Qt::CaseInsensitive) == 0 || each.title.compare(m_asked, Qt::CaseInsensitive) == 0)
            m_ids.append(each.id);
    }
}

// O nome gravado no hino também vale: um hino avulso pode vir de um hinário fora da lista.
bool HymnalFilter::accepts(const Hymn &hymn) const
{
    return isEmpty() || m_ids.contains(hymn.hymnalId) || hymn.hymnalName.compare(m_asked, Qt::CaseInsensitive) == 0;
}

} // namespace fourclip::meuhinario
