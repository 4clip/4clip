#include "QtUpdateTransfer.h"

#include <QFile>
#include <QNetworkReply>
#include <QTimer>

namespace fourclip {

QtUpdateTransfer::QtUpdateTransfer(QNetworkReply *reply, std::unique_ptr<QFile> file, qint64 maxBytes,
                                   QObject *parent)
    : UpdateTransfer(parent)
    , m_reply(reply)
    , m_file(std::move(file))
    , m_maxBytes(maxBytes)
{
    reply->setParent(this);
    connect(reply, &QNetworkReply::readyRead, this, &QtUpdateTransfer::receive);
    connect(reply, &QNetworkReply::finished, this, &QtUpdateTransfer::complete);
    if (m_file && !m_file->isOpen())
        fail(QStringLiteral("não deu para criar %1: %2").arg(m_file->fileName(), m_file->errorString()));
}

QtUpdateTransfer::~QtUpdateTransfer()
{
    abort();
}

void QtUpdateTransfer::abort()
{
    m_done = true;
    if (m_reply) {
        m_reply->disconnect(this);
        m_reply->abort();
    }
    if (m_file)
        m_file->close();
}

void QtUpdateTransfer::receive()
{
    if (m_done || !m_reply)
        return;
    const QByteArray chunk = m_reply->readAll();
    m_received += chunk.size();
    if (m_received > m_maxBytes)
        return fail(QStringLiteral("maior que o esperado (%1 bytes)").arg(m_maxBytes));
    if (!m_file) {
        m_data += chunk;
    } else {
        m_hash.addData(chunk);
        if (m_file->write(chunk) != chunk.size())
            return fail(QStringLiteral("não deu para gravar %1: %2").arg(m_file->fileName(), m_file->errorString()));
    }
    emit progress(m_received);
}

void QtUpdateTransfer::complete()
{
    if (m_done || !m_reply)
        return;
    receive();
    if (m_done)
        return;
    if (m_reply->error() != QNetworkReply::NoError)
        return fail(m_reply->errorString());
    const int status = m_reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (status != 0 && status != 200)
        return fail(QStringLiteral("HTTP %1").arg(status));
    finish();
}

void QtUpdateTransfer::fail(const QString &error)
{
    m_error = error.isEmpty() ? QStringLiteral("falha") : error;
    finish();
}

void QtUpdateTransfer::finish()
{
    if (m_file && !m_file->flush() && m_error.isEmpty())
        m_error = m_file->errorString();
    abort();
    // Na fila: quem pediu ainda pode estar dentro de fetch()/download() quando o arquivo não abre.
    QTimer::singleShot(0, this, &UpdateTransfer::finished);
}

} // namespace fourclip
