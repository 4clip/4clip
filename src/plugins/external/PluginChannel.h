#pragma once

#include <QByteArray>
#include <QObject>
#include <QPointer>
#include <QTimer>

class QLocalServer;
class QLocalSocket;

namespace fourclip {

// Porta de entrada de um processo de plugin: um QLocalServer só dele (nome aleatório, só o
// usuário atual). Cada conexão manda o token na primeira linha antes de chegar ao Qt Remote
// Objects; a linha diz o papel: "<token>" é o canal principal (PluginBridge) e
// "<token> controllers" o dos controladores do QML do pacote. Um papel só uma vez, um aperto de
// mão por vez; com os dois papéis atendidos o servidor fecha. Ver BridgeProtocol.h.
class PluginChannel : public QObject
{
    Q_OBJECT

public:
    explicit PluginChannel(int handshakeTimeoutMs, QObject *parent = nullptr);

    // Abre o servidor. false: o sistema recusou (o motivo vai para o log).
    bool listen();
    QString serverName() const;
    QByteArray token() const { return m_token; }

signals:
    // Canal principal com o token certo. O socket passa a ser de quem recebe (mude o parent).
    void authenticated(QLocalSocket *socket);
    // Canal dos controladores com o token certo. O socket passa a ser de quem recebe.
    void controllersConnected(QLocalSocket *socket);
    // Token errado, papel repetido, linha grande demais, atraso ou conexão fechada antes do token,
    // só enquanto a ponte não foi autenticada. Depois dela, a conexão errada só é desligada.
    void rejected(const QString &reason);

private:
    enum class Role { None, Bridge, Controllers };

    void accept();
    void readToken();
    Role roleOf(const QByteArray &line) const;
    void handOver(Role role);
    void closeWhenDone();
    void reject(const QString &reason);

    QLocalServer *m_server = nullptr;
    QPointer<QLocalSocket> m_socket; // a conexão esperando o token
    QTimer m_timeout;
    QByteArray m_token;
    bool m_bridgeTaken = false;
    bool m_controllersTaken = false;
};

} // namespace fourclip
