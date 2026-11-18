#pragma once

#include "WebSocketApiServer.h"

#include <QAbstractListModel>
#include <QList>
#include <QtQml/qqmlregistration.h>

namespace take {

// Aparelhos e programas conectados à API agora (Configurações › API e WebSocket).
class ApiClientModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Role {
        ClientIdRole = Qt::UserRole + 1, // para App.api.disconnectClient(id)
        NameRole,                        // o nome que o cliente mandou no hello
        AddressRole,                     // IP
        ConnectedAtRole,                 // QDateTime de quando entrou
    };

    explicit ApiClientModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return int(m_clients.size()); }
    const QList<ApiClientInfo> &clients() const { return m_clients; }

    void add(const ApiClientInfo &client);
    void remove(int clientId);

signals:
    void countChanged();

private:
    QList<ApiClientInfo> m_clients;
};

} // namespace take
