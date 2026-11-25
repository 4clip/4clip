#pragma once

#include <QJsonObject>
#include <QString>

class QWebSocket;

namespace fourclip {

// O que os dois servidores WebSocket (a API do 4clip e o obs-websocket) fazem igual com um socket.
namespace ApiSocketTools {

// Um cliente que não responde ao fechamento é derrubado depois disto.
inline constexpr int CloseGraceMs = 1000;

// IPv4 sem o prefixo "::ffff:" quando o cliente veio por IPv4.
QString peerAddress(const QWebSocket *socket);

// O frame também: sem isso o Qt junta um frame inteiro (de qualquer tamanho) antes de olhar o
// tamanho da mensagem. Acima do limite, o Qt fecha com 1009.
void limitIncoming(QWebSocket *socket, int bytes);

// Manda o close e, se o outro lado não responder em CloseGraceMs, derruba. Nulo é ignorado.
void closeSocket(QWebSocket *socket, int code, const QString &reason);

// JSON compacto numa mensagem de texto. Nulo é ignorado.
void sendJson(QWebSocket *socket, const QJsonObject &message);

} // namespace ApiSocketTools
} // namespace fourclip
