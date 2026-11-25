#include "LinkRelay.h"

#include "Logging.h"

#include <QCryptographicHash>
#include <QLocalServer>
#include <QLocalSocket>

#include <utility>

namespace fourclip {

namespace {

constexpr char MessageEnd = '\n';
constexpr int SettingsHashLength = 12;
// Leitura e escrita mesmo só mandando: no Windows, o QLocalSocket só de escrita tenta ler o pipe
// aberto sem permissão de leitura, acha que ele fechou e desconecta antes de mandar.
constexpr QIODevice::OpenMode PipeMode = QIODevice::ReadWrite;

} // namespace

LinkRelay::LinkRelay(QString serverName, QObject *parent)
    : QObject(parent)
    , m_serverName(std::move(serverName))
    , m_server(new QLocalServer(this))
{
    // Só este usuário entrega links a este 4clip.
    m_server->setSocketOptions(QLocalServer::UserAccessOption);
    connect(m_server, &QLocalServer::newConnection, this, &LinkRelay::accept);
}

QString LinkRelay::defaultServerName()
{
    const QString base = QStringLiteral("io.fourclip.studio.links");
    const QByteArray settings = qgetenv("FOURCLIP_SETTINGS");
    if (settings.isEmpty())
        return base;
    const QByteArray hash = QCryptographicHash::hash(settings, QCryptographicHash::Sha1).toHex();
    return base + QLatin1Char('.') + QString::fromLatin1(hash.left(SettingsHashLength));
}

QUrl LinkRelay::linkIn(const QStringList &arguments)
{
    for (const QString &argument : arguments.mid(1)) {
        const QUrl link(argument);
        if (argument.size() <= MaxMessageBytes && isFourclipLink(link))
            return link;
    }
    return {};
}

bool LinkRelay::send(const QString &serverName, const QUrl &link)
{
    const QByteArray message = link.toEncoded() + MessageEnd;
    if (!isFourclipLink(link) || message.size() > MaxMessageBytes)
        return false;
    QLocalSocket socket;
    socket.connectToServer(serverName, PipeMode);
    if (!socket.waitForConnected(SendTimeoutMs))
        return false;
    socket.write(message);
    // No Windows o pipe pode aceitar tudo já no write (nada fica pendente) e aí o
    // waitForBytesWritten devolve false sem ter falhado.
    const bool sent = socket.bytesToWrite() == 0 || socket.waitForBytesWritten(SendTimeoutMs);
    socket.disconnectFromServer();
    return sent;
}

bool LinkRelay::listen()
{
    // Pergunta antes de escutar: no Linux e no macOS, escutar com acesso restrito ao usuário
    // toma o nome de quem já escutava.
    if (someoneListens(m_serverName))
        return false;
    // Sobra de um 4clip que fechou sem limpar: o nome está preso a ninguém.
    QLocalServer::removeServer(m_serverName);
    const bool listening = m_server->listen(m_serverName);
    if (!listening)
        qCWarning(lcApp) << "Links fourclip:// não serão recebidos de outro processo:" << m_server->errorString();
    return listening;
}

void LinkRelay::accept()
{
    while (QLocalSocket *socket = m_server->nextPendingConnection()) {
        connect(socket, &QLocalSocket::readyRead, this, [this, socket] { read(socket); });
        connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
    }
}

// Uma linha por conexão. Quem manda mais do que cabe num link é desligado sem resposta.
void LinkRelay::read(QLocalSocket *socket)
{
    if (!socket->canReadLine()) {
        if (socket->bytesAvailable() >= MaxMessageBytes)
            socket->abort();
        return;
    }
    const QByteArray line = socket->readLine(MaxMessageBytes + 1).trimmed();
    socket->disconnectFromServer();
    const QUrl link = QUrl::fromEncoded(line, QUrl::StrictMode);
    if (isFourclipLink(link))
        emit received(link);
    else
        qCWarning(lcApp) << "Mensagem ignorada no canal de links: não é um link fourclip:";
}

bool LinkRelay::isFourclipLink(const QUrl &link)
{
    return link.isValid() && link.scheme().compare(QLatin1String("fourclip"), Qt::CaseInsensitive) == 0;
}

bool LinkRelay::someoneListens(const QString &serverName)
{
    QLocalSocket probe;
    probe.connectToServer(serverName, PipeMode);
    return probe.waitForConnected(SendTimeoutMs);
}

} // namespace fourclip
