#pragma once

#include <QByteArray>
#include <QObject>
#include <QPointer>
#include <QTimer>

class QLocalServer;
class QLocalSocket;

namespace take {

// Porta de entrada de um processo de plugin: um QLocalServer só dele (nome aleatório, só o
// usuário atual), que aceita uma única conexão e confere o token de uma vez na primeira linha
// antes de entregar o socket ao Qt Remote Objects. Ver BridgeProtocol.h.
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
    // Token certo. O socket passa a ser de quem recebe (mude o parent).
    void authenticated(QLocalSocket *socket);
    // Token errado, linha grande demais, atraso ou conexão fechada antes do token.
    void rejected(const QString &reason);

private:
    void accept();
    void readToken();
    void reject(const QString &reason);

    QLocalServer *m_server = nullptr;
    QPointer<QLocalSocket> m_socket;
    QTimer m_timeout;
    QByteArray m_token;
};

} // namespace take
