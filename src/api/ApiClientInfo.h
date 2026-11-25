#pragma once

#include <QDateTime>
#include <QString>

namespace fourclip {

// Um aparelho ou programa conectado e autenticado, em qualquer um dos servidores WebSocket.
struct ApiClientInfo
{
    // Por qual protocolo entrou: a API do 4clip ou o obs-websocket. A tela mostra o rótulo.
    static inline const QString FourclipProtocol = QStringLiteral("fourclip");
    static inline const QString ObsWebSocketProtocol = QStringLiteral("obs-websocket");

    int id = 0;      // único entre os servidores (ApiClientIds)
    QString name;    // o "client" do hello ("Stream Deck XL", "4clip Remoto"); vazio no obs-websocket
    QString address; // IP de onde veio
    QDateTime connectedAt;
    QString tokenId;   // o token do hello (ApiPrincipalTokenId para o principal)
    QString tokenName; // vazio no principal
    QString protocol = FourclipProtocol;

    bool operator==(const ApiClientInfo &) const = default;
};

// Ids dos clientes conectados, únicos entre os servidores WebSocket: o ApiController diz a
// qual servidor um id pertence para desconectá-lo. Um servidor sem contador compartilhado usa
// o seu próprio.
class ApiClientIds
{
public:
    int next() { return m_next++; }

private:
    int m_next = 1;
};

} // namespace fourclip
