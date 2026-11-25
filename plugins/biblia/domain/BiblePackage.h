#pragma once

#include "BibleTypes.h"

#include <QHash>
#include <QList>
#include <QMap>
#include <QString>

namespace fourclip::biblia {

// Uma versão inteira da Bíblia em memória, já validada pelo PackageReader. Classe de valor:
// livros na ordem do pacote e versículos por (livro, capítulo).
class BiblePackage
{
public:
    using Chapters = QMap<int, QList<Verse>>;

    BiblePackage() = default;
    BiblePackage(VersionInfo version, QList<Book> books, QHash<QString, Chapters> chapters);

    const VersionInfo &version() const { return m_version; }
    const QList<Book> &books() const { return m_books; }
    // nullptr se a versão não tem o livro.
    const Book *book(const QString &code) const;
    // Vazio se o livro ou o capítulo não existem.
    QList<Verse> chapter(const QString &code, int number) const;
    // Registros com texto (os que viram tela), em todos os livros.
    int verseCount() const { return m_verseCount; }
    bool isEmpty() const { return m_books.isEmpty(); }

private:
    VersionInfo m_version;
    QList<Book> m_books;
    QHash<QString, Chapters> m_chapters;
    int m_verseCount = 0;
};

} // namespace fourclip::biblia
