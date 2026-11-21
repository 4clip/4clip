#include "CounterPage.h"

#include <QHostAddress>
#include <QRandomGenerator>
#include <QTcpSocket>

namespace exemplo {

namespace {

constexpr int SecretHexDigits = 16;
const char *const RequestKey = "request";

const QByteArray PageHtml = QByteArrayLiteral(
    "<!doctype html><html><head><meta charset=\"utf-8\"><style>"
    "html,body{margin:0;background:transparent;font-family:sans-serif}"
    "#n{position:absolute;left:96px;bottom:96px;padding:24px 56px;border-radius:24px;"
    "background:rgba(0,0,0,.6);color:#fff;font-size:120px}"
    "</style></head><body><div id=\"n\">0</div><script>"
    "setInterval(async()=>{try{const r=await fetch('count');"
    "document.getElementById('n').textContent=await r.text()}catch(e){}},500)"
    "</script></body></html>");

QByteArray response(const QByteArray &status, const QByteArray &type, const QByteArray &body)
{
    return "HTTP/1.1 " + status + "\r\nContent-Type: " + type + "\r\nContent-Length: "
         + QByteArray::number(body.size()) + "\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n" + body;
}

} // namespace

CounterPage::CounterPage(QObject *parent)
    : QObject(parent)
    , m_secret(QByteArray::number(QRandomGenerator::system()->generate64(), 16).rightJustified(SecretHexDigits, '0'))
{
    connect(&m_server, &QTcpServer::newConnection, this, &CounterPage::accept);
}

bool CounterPage::listen(int port)
{
    if (m_server.isListening())
        return true;
    return port > 0 && m_server.listen(QHostAddress::LocalHost, quint16(port));
}

QUrl CounterPage::url() const
{
    if (!m_server.isListening())
        return {};
    return QUrl(QStringLiteral("http://127.0.0.1:%1/%2/").arg(m_server.serverPort()).arg(QString::fromLatin1(m_secret)));
}

void CounterPage::accept()
{
    while (QTcpSocket *socket = m_server.nextPendingConnection()) {
        connect(socket, &QTcpSocket::readyRead, this, [this, socket] { read(socket); });
        connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
    }
}

// Junta o pedido até o fim dos cabeçalhos e responde pela primeira linha ("GET /caminho HTTP/1.1").
void CounterPage::read(QTcpSocket *socket)
{
    const QByteArray request = socket->property(RequestKey).toByteArray() + socket->readAll();
    if (!request.contains("\r\n\r\n") && request.size() < MaxRequestBytes) {
        socket->setProperty(RequestKey, request);
        return;
    }
    const QList<QByteArray> line = request.left(request.indexOf("\r\n")).split(' ');
    const bool get = line.size() == 3 && line.at(0) == "GET";
    socket->write(get ? answerFor(line.at(1)) : response("405 Method Not Allowed", "text/plain", {}));
    socket->disconnectFromHost();
}

QByteArray CounterPage::answerFor(const QByteArray &path) const
{
    const QByteArray root = '/' + m_secret + '/';
    if (path == root)
        return response("200 OK", "text/html; charset=utf-8", PageHtml);
    if (path == root + "count")
        return response("200 OK", "text/plain", QByteArray::number(m_count));
    return response("404 Not Found", "text/plain", {});
}

} // namespace exemplo
