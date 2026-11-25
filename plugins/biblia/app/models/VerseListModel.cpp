#include "VerseListModel.h"

#include <utility>

namespace fourclip::biblia {

VerseListModel::VerseListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int VerseListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_verses.size());
}

QVariant VerseListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_verses.size())
        return {};
    const Verse &verse = m_verses.at(index.row());
    switch (role) {
    case NumberRole: return verse.number;
    case LabelRole: return verse.label();
    case TextRole: return verse.text;
    case BlankRole: return verse.isBlank();
    case InRangeRole: return inRange(verse);
    case CurrentRole: return isCurrent(verse);
    default: return {};
    }
}

QHash<int, QByteArray> VerseListModel::roleNames() const
{
    return {{NumberRole, "number"}, {LabelRole, "label"},     {TextRole, "text"},
            {BlankRole, "blank"},   {InRangeRole, "inRange"}, {CurrentRole, "current"}};
}

void VerseListModel::setVerses(const QList<Verse> &verses)
{
    if (verses == m_verses)
        return;
    const bool countChanges = verses.size() != m_verses.size();
    beginResetModel();
    m_verses = verses;
    endResetModel();
    if (countChanges)
        emit countChanged();
}

void VerseListModel::setRange(int start, int end, int current)
{
    QList<std::pair<bool, bool>> old;
    old.reserve(m_verses.size());
    for (const Verse &verse : std::as_const(m_verses))
        old.append({inRange(verse), isCurrent(verse)});
    m_start = start;
    m_end = end;
    m_current = current;
    for (int row = 0; row < m_verses.size(); ++row) {
        QList<int> roles;
        if (old.at(row).first != inRange(m_verses.at(row)))
            roles.append(InRangeRole);
        if (old.at(row).second != isCurrent(m_verses.at(row)))
            roles.append(CurrentRole);
        if (!roles.isEmpty())
            emit dataChanged(index(row), index(row), roles);
    }
}

} // namespace fourclip::biblia
