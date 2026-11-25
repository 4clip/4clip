#include "ApiClientModel.h"

#include <algorithm>

namespace fourclip {

ApiClientModel::ApiClientModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int ApiClientModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant ApiClientModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid))
        return {};
    const ApiClientInfo &client = m_clients.at(index.row());
    switch (role) {
    case ClientIdRole: return client.id;
    case NameRole: return client.name;
    case AddressRole: return client.address;
    case ConnectedAtRole: return client.connectedAt;
    case TokenNameRole: return client.tokenName;
    case ProtocolRole: return client.protocol;
    default: return {};
    }
}

QHash<int, QByteArray> ApiClientModel::roleNames() const
{
    return {
        {ClientIdRole, "clientId"},
        {NameRole, "name"},
        {AddressRole, "address"},
        {ConnectedAtRole, "connectedAt"},
        {TokenNameRole, "tokenName"},
        {ProtocolRole, "protocol"},
    };
}

int ApiClientModel::countFor(const QString &protocol) const
{
    return int(std::count_if(m_clients.cbegin(), m_clients.cend(),
                             [&protocol](const ApiClientInfo &client) { return client.protocol == protocol; }));
}

void ApiClientModel::add(const ApiClientInfo &client)
{
    const int row = count();
    beginInsertRows({}, row, row);
    m_clients.append(client);
    endInsertRows();
    emit countChanged();
}

void ApiClientModel::remove(int clientId)
{
    const auto found = std::find_if(m_clients.cbegin(), m_clients.cend(),
                                    [clientId](const ApiClientInfo &client) { return client.id == clientId; });
    if (found == m_clients.cend())
        return;
    const int row = int(found - m_clients.cbegin());
    beginRemoveRows({}, row, row);
    m_clients.removeAt(row);
    endRemoveRows();
    emit countChanged();
}

void ApiClientModel::renameToken(const QString &tokenId, const QString &name)
{
    for (qsizetype row = 0; row < m_clients.size(); ++row) {
        ApiClientInfo &client = m_clients[row];
        if (client.tokenId != tokenId || client.tokenName == name)
            continue;
        client.tokenName = name;
        emit dataChanged(index(int(row)), index(int(row)), {TokenNameRole});
    }
}

} // namespace fourclip
