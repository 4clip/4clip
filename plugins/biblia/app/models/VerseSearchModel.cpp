#include "VerseSearchModel.h"

namespace fourclip::biblia {

VerseSearchModel::VerseSearchModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int VerseSearchModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_rows.size());
}

QVariant VerseSearchModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_rows.size())
        return {};
    const Row &row = m_rows.at(index.row());
    switch (role) {
    case ReferenceRole: return row.reference;
    case TextRole: return row.text;
    case BookRole: return row.book;
    case ChapterRole: return row.chapter;
    case NumberRole: return row.number;
    default: return {};
    }
}

QHash<int, QByteArray> VerseSearchModel::roleNames() const
{
    return {{ReferenceRole, "reference"}, {TextRole, "text"}, {BookRole, "book"}, {ChapterRole, "chapter"},
            {NumberRole, "number"}};
}

void VerseSearchModel::setRows(const QList<Row> &rows)
{
    if (rows == m_rows)
        return;
    const bool countChanges = rows.size() != m_rows.size();
    beginResetModel();
    m_rows = rows;
    endResetModel();
    if (countChanges)
        emit countChanged();
}

} // namespace fourclip::biblia
