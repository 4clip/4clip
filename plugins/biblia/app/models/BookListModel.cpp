#include "BookListModel.h"

#include "BookNames.h"

#include <algorithm>

namespace fourclip::biblia {

BookListModel::BookListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int BookListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_books.size());
}

QVariant BookListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_books.size())
        return {};
    const Book &book = m_books.at(index.row());
    switch (role) {
    case CodeRole: return book.code;
    case NameRole: return book.name;
    case AbbreviationRole: return BookNames::abbreviation(book);
    case ChapterCountRole: return int(book.chapters.size());
    default: return {};
    }
}

QHash<int, QByteArray> BookListModel::roleNames() const
{
    return {{CodeRole, "code"}, {NameRole, "name"}, {AbbreviationRole, "abbreviation"}, {ChapterCountRole, "chapterCount"}};
}

int BookListModel::rowOf(const QString &code) const
{
    const auto found = std::find_if(m_books.cbegin(), m_books.cend(), [&code](const Book &book) { return book.code == code; });
    return found == m_books.cend() ? -1 : int(found - m_books.cbegin());
}

void BookListModel::setBooks(const QList<Book> &books)
{
    if (books == m_books)
        return;
    const bool countChanges = books.size() != m_books.size();
    beginResetModel();
    m_books = books;
    endResetModel();
    if (countChanges)
        emit countChanged();
}

} // namespace fourclip::biblia
