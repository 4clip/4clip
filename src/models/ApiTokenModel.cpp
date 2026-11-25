#include "ApiTokenModel.h"

namespace fourclip {

ApiTokenModel::ApiTokenModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int ApiTokenModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant ApiTokenModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid))
        return {};
    const Row &row = m_rows.at(index.row());
    switch (role) {
    case TokenIdRole: return row.token.id;
    case NameRole: return row.token.name;
    case MaskedRole: return row.masked;
    case PermissionsRole: return apiPermissionKeys(row.token.permissions);
    case CreatedAtRole: return row.token.createdAt;
    case LastUsedAtRole: return row.token.lastUsedAt;
    default: return {};
    }
}

QHash<int, QByteArray> ApiTokenModel::roleNames() const
{
    return {
        {TokenIdRole, "tokenId"},
        {NameRole, "name"},
        {MaskedRole, "masked"},
        {PermissionsRole, "permissions"},
        {CreatedAtRole, "createdAt"},
        {LastUsedAtRole, "lastUsedAt"},
    };
}

void ApiTokenModel::append(const Row &row)
{
    const int at = count();
    beginInsertRows({}, at, at);
    m_rows.append(row);
    endInsertRows();
    emit countChanged();
}

void ApiTokenModel::update(const ApiClientToken &token)
{
    const int at = rowOf(token.id);
    if (at < 0)
        return;
    ApiClientToken &current = m_rows[at].token;
    QList<int> roles;
    if (current.name != token.name)
        roles.append(NameRole);
    if (current.permissions != token.permissions)
        roles.append(PermissionsRole);
    if (current.lastUsedAt != token.lastUsedAt)
        roles.append(LastUsedAtRole);
    current = token;
    if (!roles.isEmpty())
        emit dataChanged(index(at), index(at), roles);
}

void ApiTokenModel::remove(const QString &tokenId)
{
    const int at = rowOf(tokenId);
    if (at < 0)
        return;
    beginRemoveRows({}, at, at);
    m_rows.removeAt(at);
    endRemoveRows();
    emit countChanged();
}

int ApiTokenModel::rowOf(const QString &tokenId) const
{
    for (qsizetype i = 0; i < m_rows.size(); ++i) {
        if (m_rows.at(i).token.id == tokenId)
            return int(i);
    }
    return -1;
}

} // namespace fourclip
