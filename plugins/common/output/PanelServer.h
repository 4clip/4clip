#pragma once

#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QTcpServer>
#include <QUrl>
#include <QWebSocketServer>

class QTcpSocket;
class QWebSocket;

namespace take::plugincommon {

// Servidor local do plugin (permissão "localServer"): só em 127.0.0.1, porta escolhida pelo
// sistema (ou a dada em Options), aberto no primeiro uso. Cada input ganha um caminho com token
// aleatório (/panel/<token>) que serve a página do plugin (por padrão o panel.html do Meu
// Hinário, cópia em plugins/common/resources/, recurso :/plugincommon/panel.html), e o estado da
// tela vai por WebSocket em /panel/<token>/ws, como o contrato do panel.html: `revision` só
// cresce e uma conexão nova recebe o estado atual na hora (a página não pisca ao recarregar).
// Imagens de fundo do cache saem em /storage/<nome>, só as registradas por storagePath.
// Outro plugin (o Placar) usa o mesmo servidor com outro prefixo e outra página (Options).
class PanelServer : public QObject
{
    Q_OBJECT

public:
    struct Options
    {
        QString pathPrefix = QStringLiteral("/panel/"); // começa e termina com "/"
        QString pageResource = QStringLiteral(":/plugincommon/panel.html");
        quint16 port = 0; // 0: o sistema escolhe (TAKE_PLUGIN_PORT de um plugin instalado)
    };

    explicit PanelServer(QObject *parent = nullptr);
    explicit PanelServer(Options options, QObject *parent = nullptr);
    ~PanelServer() override;

    // A página do input; vazia se o servidor não abriu.
    QUrl pageUrl(int input);
    void forget(int input);
    // Mensagem `state` (PanelMessage) do input: ganha `session` e `revision` e vai às páginas
    // abertas dele.
    void publish(int input, QJsonObject state);
    // O caminho /storage/... em que a imagem do cache aparece para a página; vazio sem arquivo.
    QString storagePath(const QString &file);

private:
    bool ensureListening();
    void acceptConnections();
    void readRequest(QTcpSocket *socket);
    void acceptWebSocket();
    void serve(QTcpSocket *socket, const QString &path);
    static void reply(QTcpSocket *socket, const QByteArray &status, const QByteArray &type, const QByteArray &body);
    int inputOfPath(const QString &path, const QString &suffix) const;
    void send(QWebSocket *client, const QJsonObject &state) const;

    Options m_options;
    QTcpServer m_http;
    QWebSocketServer m_sockets;
    QString m_session;
    int m_revision = 0;
    QHash<int, QString> m_tokens; // input → token
    QHash<int, QJsonObject> m_states;
    QHash<int, QList<QPointer<QWebSocket>>> m_clients;
    QHash<QString, QString> m_storage; // "/storage/<nome>" → arquivo do cache
};

} // namespace take::plugincommon
