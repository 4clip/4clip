#include "ApiClientModel.h"

#include <algorithm>

namespace take {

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
    };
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

} // namespace take
