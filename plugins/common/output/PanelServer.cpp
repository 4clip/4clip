#include "PanelServer.h"

#include "PluginCommonLogging.h"

#include <QFile>
#include <QFileInfo>
#include <QHostAddress>
#include <QJsonDocument>
#include <QRandomGenerator>
#include <QTcpSocket>
#include <QWebSocket>

#include <utility>

namespace take::plugincommon {

namespace {

const QString SocketSuffix = QStringLiteral("/ws");
const QString StoragePrefix = QStringLiteral("/storage/");
constexpr qsizetype MaxRequestHeader = 8 * 1024;
constexpr int TokenWords = 4; // 128 bits

QString randomToken()
{
    QString token;
    for (int word = 0; word < TokenWords; ++word)
        token += QString::number(QRandomGenerator::system()->generate(), 16).rightJustified(8, QLatin1Char('0'));
    return token;
}

QByteArray contentTypeOf(const QString &file)
{
    const QString suffix = QFileInfo(file).suffix().toLower();
    if (suffix == QLatin1String("png"))
        return "image/png";
    if (suffix == QLatin1String("webp"))
        return "image/webp";
    return "image/jpeg";
}

} // namespace

PanelServer::PanelServer(QObject *parent)
    : PanelServer(Options{}, parent)
{
}

PanelServer::PanelServer(Options options, QObject *parent)
    : QObject(parent)
    , m_options(std::move(options))
    , m_sockets(QStringLiteral("Take"), QWebSocketServer::NonSecureMode)
    , m_session(randomToken())
{
    connect(&m_http, &QTcpServer::newConnection, this, &PanelServer::acceptConnections);
    connect(&m_sockets, &QWebSocketServer::newConnection, this, &PanelServer::acceptWebSocket);
}

PanelServer::~PanelServer() = default;

QUrl PanelServer::pageUrl(int input)
{
    if (!ensureListening())
        return {};
    QString &token = m_tokens[input];
    if (token.isEmpty())
        token = randomToken();
    return QUrl(QStringLiteral("http://127.0.0.1:%1%2%3").arg(m_http.serverPort()).arg(m_options.pathPrefix, token));
}

void PanelServer::forget(int input)
{
    m_tokens.remove(input);
    m_states.remove(input);
    for (const QPointer<QWebSocket> &client : m_clients.take(input)) {
        if (client)
            client->close();
    }
}

void PanelServer::publish(int input, QJsonObject state)
{
    state.insert(QStringLiteral("session"), m_session);
    state.insert(QStringLiteral("revision"), ++m_revision);
    m_states.insert(input, state);
    for (const QPointer<QWebSocket> &client : std::as_const(m_clients[input])) {
        if (client)
            send(client, state);
    }
}

QString PanelServer::storagePath(const QString &file)
{
    if (file.isEmpty() || !QFileInfo::exists(file))
        return {};
    for (auto it = m_storage.cbegin(); it != m_storage.cend(); ++it) {
        if (it.value() == file)
            return it.key();
    }
    const QString path = StoragePrefix + QStringLiteral("fundo-%1.%2").arg(m_storage.size() + 1).arg(QFileInfo(file).suffix());
    m_storage.insert(path, file);
    return path;
}

bool PanelServer::ensureListening()
{
    if (m_http.isListening())
        return true;
    if (!m_http.listen(QHostAddress::LocalHost, m_options.port)) {
        qCWarning(lcPluginCommon) << "Servidor local do plugin não abriu:" << m_http.errorString();
        return false;
    }
    qCInfo(lcPluginCommon) << "Servidor local do plugin na porta" << m_http.serverPort();
    return true;
}

void PanelServer::acceptConnections()
{
    while (QTcpSocket *socket = m_http.nextPendingConnection()) {
        connect(socket, &QTcpSocket::readyRead, this, [this, socket] { readRequest(socket); });
        connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
    }
}

// Só espia o cabeçalho (peek): um pedido de WebSocket segue inteiro para o QWebSocketServer.
void PanelServer::readRequest(QTcpSocket *socket)
{
    const QByteArray head = socket->peek(MaxRequestHeader);
    if (!head.contains("\r\n\r\n")) {
        if (head.size() >= MaxRequestHeader)
            socket->abort();
        return;
    }
    const QList<QByteArray> requestLine = head.left(head.indexOf("\r\n")).split(' ');
    const QString path = requestLine.size() >= 2 ? QString::fromUtf8(requestLine.at(1)).section(QLatin1Char('?'), 0, 0)
                                                 : QString();
    if (path.endsWith(SocketSuffix) && inputOfPath(path, SocketSuffix) >= 0) {
        socket->disconnect(); // o QWebSocketServer fica com o socket (e o apaga)
        m_sockets.handleConnection(socket);
        return;
    }
    QObject::disconnect(socket, &QTcpSocket::readyRead, this, nullptr);
    socket->readAll();
    serve(socket, path);
}

void PanelServer::serve(QTcpSocket *socket, const QString &path)
{
    if (inputOfPath(path, {}) >= 0) {
        QFile panel(m_options.pageResource);
        if (panel.open(QIODevice::ReadOnly)) {
            reply(socket, "200 OK", "text/html; charset=utf-8", panel.readAll());
            return;
        }
    }
    if (const QString file = m_storage.value(path); !file.isEmpty()) {
        QFile image(file);
        if (image.open(QIODevice::ReadOnly)) {
            reply(socket, "200 OK", contentTypeOf(file), image.readAll());
            return;
        }
    }
    reply(socket, "404 Not Found", "text/plain; charset=utf-8", "not found");
}

void PanelServer::reply(QTcpSocket *socket, const QByteArray &status, const QByteArray &type, const QByteArray &body)
{
    socket->write("HTTP/1.1 " + status + "\r\nContent-Type: " + type + "\r\nContent-Length: "
                  + QByteArray::number(body.size()) + "\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n");
    socket->write(body);
    socket->disconnectFromHost();
}

void PanelServer::acceptWebSocket()
{
    while (QWebSocket *client = m_sockets.nextPendingConnection()) {
        const int input = inputOfPath(client->requestUrl().path(), SocketSuffix);
        connect(client, &QWebSocket::disconnected, client, &QObject::deleteLater);
        if (input < 0) {
            client->close();
            continue;
        }
        m_clients[input].removeAll(nullptr);
        m_clients[input].append(client);
        if (const auto state = m_states.constFind(input); state != m_states.cend())
            send(client, *state);
    }
}

// <prefixo><token> (página) ou <prefixo><token>/ws (WebSocket): o input do token, ou -1.
int PanelServer::inputOfPath(const QString &path, const QString &suffix) const
{
    const QString &prefix = m_options.pathPrefix;
    if (!path.startsWith(prefix) || !path.endsWith(suffix))
        return -1;
    const QString token = path.mid(prefix.size(), path.size() - prefix.size() - suffix.size());
    for (auto it = m_tokens.cbegin(); it != m_tokens.cend(); ++it) {
        if (it.value() == token)
            return it.key();
    }
    return -1;
}

void PanelServer::send(QWebSocket *client, const QJsonObject &state) const
{
    client->sendTextMessage(QString::fromUtf8(QJsonDocument(state).toJson(QJsonDocument::Compact)));
}

} // namespace take::plugincommon
