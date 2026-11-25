#include "ApiSocketTools.h"

#include <QJsonDocument>
#include <QTimer>
#include <QWebSocket>

namespace fourclip::ApiSocketTools {

QString peerAddress(const QWebSocket *socket)
{
    bool isIpv4 = false;
    const quint32 ipv4 = socket->peerAddress().toIPv4Address(&isIpv4);
    return isIpv4 ? QHostAddress(ipv4).toString() : socket->peerAddress().toString();
}

void limitIncoming(QWebSocket *socket, int bytes)
{
    socket->setMaxAllowedIncomingFrameSize(quint64(bytes));
    socket->setMaxAllowedIncomingMessageSize(quint64(bytes));
}

void closeSocket(QWebSocket *socket, int code, const QString &reason)
{
    if (!socket)
        return;
    socket->close(QWebSocketProtocol::CloseCode(code), reason);
    QTimer::singleShot(CloseGraceMs, socket, [socket] { socket->abort(); });
}

void sendJson(QWebSocket *socket, const QJsonObject &message)
{
    if (socket)
        socket->sendTextMessage(QString::fromUtf8(QJsonDocument(message).toJson(QJsonDocument::Compact)));
}

} // namespace fourclip::ApiSocketTools
