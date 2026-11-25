#pragma once

#include "MeuHinarioTypes.h"

#include <QList>
#include <QString>

namespace fourclip::meuhinario {

// O hinário que a API do 4clip pede no parâmetro `hymnal`: o id, o nome ou o título (sem
// diferenciar maiúsculas). Vazio aceita todos. Usado por HymnCommands (abrir e pôr na fila pelo
// número) e por HymnTitleSearch, para os dois entenderem o mesmo `hymnal`.
class HymnalFilter
{
public:
    HymnalFilter(const QString &asked, const QList<Hymnal> &hymnals);

    bool isEmpty() const { return m_asked.isEmpty(); }
    bool accepts(const Hymn &hymn) const;

private:
    QString m_asked;
    QList<int> m_ids;
};

} // namespace fourclip::meuhinario
