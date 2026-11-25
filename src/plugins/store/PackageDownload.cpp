#include "PackageDownload.h"

#include "StoreLogging.h"
#include "StoreReply.h"

#include <QDir>
#include <QNetworkAccessManager>
#include <QNetworkReply>

namespace fourclip::store {

namespace {

constexpr std::chrono::seconds DownloadTimeout{30};
constexpr int HttpOk = 200;

} // namespace

PackageDownload::PackageDownload(StoreRelease release, const QString &directory, QObject *parent)
    : QObject(parent),
      m_release(std::move(release)),
      m_file(std::make_unique<QTemporaryFile>(QDir(directory).filePath(QStringLiteral("fourclip-plugin-XXXXXX.fourclipplugin"))))
{}

PackageDownload::~PackageDownload() = default;

void PackageDownload::start(QNetworkAccessManager &network, const QUrl &url)
{
    if (m_release.size <= 0 || m_release.size > MaxPackageSize) {
        emit failed(tr("O pacote é grande demais para baixar."));
        return;
    }
    if (!m_file->open()) {
        emit failed(tr("Não foi possível gravar o pacote baixado: %1").arg(m_file->errorString()));
        return;
    }
    m_reply = new StoreReply(network.get(StoreReply::request(url, DownloadTimeout)), this);
    QNetworkReply &reply = m_reply->reply();
    connect(&reply, &QNetworkReply::metaDataChanged, this, &PackageDownload::checkDeclaredLength);
    connect(&reply, &QNetworkReply::readyRead, this, &PackageDownload::receive);
    connect(m_reply, &StoreReply::finished, this, &PackageDownload::complete);
}

bool PackageDownload::isSuccessResponse() const
{
    const QNetworkReply &reply = m_reply->reply();
    return reply.error() == QNetworkReply::NoError
        && reply.attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == HttpOk;
}

// Recusa logo pelo cabeçalho, sem esperar os bytes chegarem.
void PackageDownload::checkDeclaredLength()
{
    const QVariant length = m_reply->reply().header(QNetworkRequest::ContentLengthHeader);
    if (isSuccessResponse() && length.isValid() && length.toLongLong() > m_release.size)
        m_reply->fail(tooLarge());
}

void PackageDownload::receive()
{
    if (!m_file || !isSuccessResponse())
        return;
    const QString error = consume(m_reply->reply().readAll());
    if (!error.isEmpty())
        m_reply->fail(error);
}

QString PackageDownload::consume(const QByteArray &chunk)
{
    m_received += chunk.size();
    if (m_received > m_release.size)
        return tooLarge();
    if (m_file->write(chunk) != chunk.size())
        return tr("Não foi possível gravar o pacote baixado: %1").arg(m_file->errorString());
    m_hash.addData(chunk);
    emit progress(m_received, m_release.size);
    return {};
}

QString PackageDownload::tooLarge()
{
    return tr("O pacote é maior que o tamanho informado pela loja.");
}

void PackageDownload::complete()
{
    QString reason = m_reply->failure();
    if (reason.isEmpty())
        reason = consume(m_reply->reply().readAll()); // o que sobrou no buffer
    if (reason.isEmpty())
        reason = verify();
    if (!reason.isEmpty()) {
        qCWarning(lcPluginStore) << "Download recusado:" << m_reply->reply().url().toDisplayString() << reason;
        m_file->remove();
        emit failed(reason);
        return;
    }
    m_file->setAutoRemove(false);
    const QString path = m_file->fileName();
    m_file.reset(); // fecha o arquivo de fato (o close() do QTemporaryFile não fecha)
    emit finished(path);
}

QString PackageDownload::verify() const
{
    if (m_received != m_release.size)
        return tr("O pacote baixado está incompleto.");
    if (m_hash.result().toHex() != m_release.sha256.toLower().toLatin1())
        return tr("O pacote baixado não confere com a loja (sha256 diferente).");
    return {};
}

} // namespace fourclip::store
