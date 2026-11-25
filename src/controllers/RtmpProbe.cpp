#include "RtmpProbe.h"

#include "Logging.h"

#include <QRandomGenerator>

namespace fourclip {

namespace {

constexpr int TimestampAndZeroBytes = 8; // começo do C1: tempo (4) e zeros (4)
constexpr int ByteValues = 256;

} // namespace

RtmpProbe::RtmpProbe(int timeoutMs, QObject *parent)
    : QObject(parent)
{
    m_timeout.setSingleShot(true);
    m_timeout.setInterval(timeoutMs);
    connect(&m_timeout, &QTimer::timeout, this, [this] { finish(Outcome::TimedOut); });
    connect(&m_socket, &QAbstractSocket::connected, this, [this] {
        if (!m_secure)
            sendHandshake();
    });
    connect(&m_socket, &QSslSocket::encrypted, this, &RtmpProbe::sendHandshake);
    connect(&m_socket, &QIODevice::readyRead, this, &RtmpProbe::onReadyRead);
    connect(&m_socket, &QAbstractSocket::errorOccurred, this, &RtmpProbe::onError);
    connect(&m_socket, &QAbstractSocket::disconnected, this, &RtmpProbe::onDisconnected);
}

void RtmpProbe::start(const QUrl &server)
{
    abort();
    m_socket.abort(); // o teste anterior que deu certo pode ainda estar fechando
    const QString scheme = server.scheme().toLower();
    m_secure = scheme == QLatin1String("rtmps");
    m_running = true;
    m_sentHandshake = false;
    m_reply.clear();
    m_clock.start();
    if ((scheme != QLatin1String("rtmp") && !m_secure) || server.host().isEmpty()) {
        finish(Outcome::InvalidAddress);
        return;
    }
    const auto port = quint16(server.port(m_secure ? RtmpsPort : RtmpPort));
    qCDebug(lcOutput) << "Testar conexão:" << scheme << server.host() << port;
    m_timeout.start();
    if (m_secure)
        m_socket.connectToHostEncrypted(server.host(), port);
    else
        m_socket.connectToHost(server.host(), port);
}

void RtmpProbe::abort()
{
    if (!m_running)
        return;
    m_running = false;
    m_timeout.stop();
    m_socket.abort();
}

void RtmpProbe::sendHandshake()
{
    if (!m_running || m_sentHandshake)
        return;
    QByteArray hello(1 + HandshakeSize, '\0');
    hello[0] = RtmpVersion;
    // C1: tempo e zeros, depois bytes quaisquer (o servidor só os devolve no S2).
    for (qsizetype i = 1 + TimestampAndZeroBytes; i < hello.size(); ++i)
        hello[i] = char(QRandomGenerator::global()->bounded(ByteValues));
    m_sentHandshake = true;
    m_socket.write(hello);
}

void RtmpProbe::onReadyRead()
{
    if (!m_running)
        return;
    m_reply += m_socket.readAll();
    if (m_reply.isEmpty())
        return;
    if (m_reply.at(0) != RtmpVersion) {
        finish(Outcome::NotRtmp);
        return;
    }
    if (m_reply.size() < 1 + HandshakeSize)
        return;
    // C2 (o S1 de volta) fecha o aperto de mão com educação antes de sair.
    m_socket.write(m_reply.mid(1, HandshakeSize));
    finish(Outcome::Reachable);
}

void RtmpProbe::onError(QAbstractSocket::SocketError error)
{
    switch (error) {
    case QAbstractSocket::HostNotFoundError: finish(Outcome::HostNotFound); break;
    case QAbstractSocket::ConnectionRefusedError: finish(Outcome::Refused); break;
    case QAbstractSocket::SslHandshakeFailedError:
    case QAbstractSocket::SslInternalError:
    case QAbstractSocket::SslInvalidUserDataError: finish(Outcome::TlsFailed); break;
    case QAbstractSocket::RemoteHostClosedError: closedEarly(); break;
    case QAbstractSocket::SocketTimeoutError: finish(Outcome::TimedOut); break;
    default: finish(Outcome::Unreachable); break;
    }
}

void RtmpProbe::onDisconnected()
{
    closedEarly();
}

void RtmpProbe::closedEarly()
{
    finish(m_sentHandshake ? Outcome::NotRtmp : Outcome::Unreachable);
}

void RtmpProbe::finish(Outcome outcome)
{
    if (!m_running)
        return;
    m_running = false;
    m_timeout.stop();
    const Result result{outcome, int(m_clock.elapsed())};
    // Deu certo: sai devagar (o C2 ainda está saindo). Senão, corta.
    // flush(): quem ouve o finished costuma apagar o probe com deleteLater, e o socket apagado
    // descarta o que ainda estava no buffer.
    if (outcome == Outcome::Reachable) {
        m_socket.flush();
        m_socket.disconnectFromHost();
    } else {
        m_socket.abort();
    }
    emit finished(result);
}

} // namespace fourclip
