#pragma once

#include "ApiClientInfo.h"

#include <QAbstractListModel>
#include <QList>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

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
        TokenNameRole,                   // nome do token usado; vazio: o principal
        ProtocolRole,                    // ApiClientInfo::FourclipProtocol ou ObsWebSocketProtocol
    };

    explicit ApiClientModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return int(m_clients.size()); }
    const QList<ApiClientInfo> &clients() const { return m_clients; }
    // Quantos entraram por este protocolo (ApiClientInfo::FourclipProtocol, ObsWebSocketProtocol).
    int countFor(const QString &protocol) const;

    void add(const ApiClientInfo &client);
    void remove(int clientId);
    // O token foi renomeado em Permissões por token.
    void renameToken(const QString &tokenId, const QString &name);

signals:
    void countChanged();

private:
    QList<ApiClientInfo> m_clients;
};

} // namespace fourclip
