#include "VersionListModel.h"

#include <algorithm>

namespace fourclip::biblia {

namespace {

bool sameVersions(const QList<VersionListModel::Row> &a, const QList<VersionListModel::Row> &b)
{
    return std::equal(a.cbegin(), a.cend(), b.cbegin(), b.cend(),
        [](const VersionListModel::Row &x, const VersionListModel::Row &y) { return x.versionId == y.versionId; });
}

} // namespace

VersionListModel::VersionListModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int VersionListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_rows.size());
}

QVariant VersionListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_rows.size())
        return {};
    const Row &row = m_rows.at(index.row());
    switch (role) {
    case VersionIdRole: return row.versionId;
    case NameRole: return row.name;
    case AbbreviationRole: return row.abbreviation;
    case RevisionRole: return row.revision;
    case PartialRole: return row.partial;
    case StateRole: return row.state;
    case SizeTextRole: return row.sizeText;
    case ErrorRole: return row.error;
    default: return {};
    }
}

QHash<int, QByteArray> VersionListModel::roleNames() const
{
    return {{VersionIdRole, "versionId"}, {NameRole, "name"},   {AbbreviationRole, "abbreviation"},
            {RevisionRole, "revision"},   {PartialRole, "partial"}, {StateRole, "state"},
            {SizeTextRole, "sizeText"},   {ErrorRole, "error"}};
}

void VersionListModel::setRows(const QList<Row> &rows)
{
    if (!sameVersions(rows, m_rows)) {
        const bool countChanges = rows.size() != m_rows.size();
        beginResetModel();
        m_rows = rows;
        endResetModel();
        if (countChanges)
            emit countChanged();
        return;
    }
    for (int row = 0; row < rows.size(); ++row) {
        const QList<int> roles = changedRoles(m_rows.at(row), rows.at(row));
        if (roles.isEmpty())
            continue;
        m_rows[row] = rows.at(row);
        emit dataChanged(index(row), index(row), roles);
    }
}

QList<int> VersionListModel::changedRoles(const Row &before, const Row &after)
{
    QList<int> roles;
    const auto check = [&roles](bool differs, int role) {
        if (differs)
            roles.append(role);
    };
    check(before.name != after.name, NameRole);
    check(before.abbreviation != after.abbreviation, AbbreviationRole);
    check(before.revision != after.revision, RevisionRole);
    check(before.partial != after.partial, PartialRole);
    check(before.state != after.state, StateRole);
    check(before.sizeText != after.sizeText, SizeTextRole);
    check(before.error != after.error, ErrorRole);
    return roles;
}

} // namespace fourclip::biblia
