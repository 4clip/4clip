#pragma once

#include "CloudDestination.h"
#include "S3Client.h"
#include "S3UploadState.h"

#include <QObject>

namespace fourclip {

// Destino S3 (e compatíveis) com envio multipart retomável: CreateMultipartUpload,
// UploadPart com Content-MD5 e SHA-256, ListParts para retomar (ou as partes guardadas, se a
// chave não pode listar), CompleteMultipartUpload e um HEAD no fim conferindo tamanho e ETag.
// Sempre multipart, mesmo arquivo pequeno (uma parte só): um caminho único, com retomada igual
// para todos. cancel() só derruba o envio; testar conexão e desistir de um envio seguem.
class S3Destination : public QObject, public CloudDestination
{
    Q_OBJECT

public:
    static constexpr qint64 MiB = 1024 * 1024;
    // O S3 recusa partes menores que 5 MiB (menos a última) e mais de 10 000 partes.
    static constexpr qint64 MinPartSize = 5 * MiB;
    static constexpr qint64 DefaultPartSize = 8 * MiB;
    static constexpr int MaxParts = 10000;

    struct Options
    {
        // Só os testes usam menos que MinPartSize (servidor falso local).
        qint64 partSize = DefaultPartSize;
    };

    struct Dependencies
    {
        QNetworkAccessManager *network = nullptr;
        CloudClock *clock = nullptr;
        BandwidthLimiter *limiter = nullptr; // vazio: sem limite
        Options options {};
    };

    explicit S3Destination(const Dependencies &dependencies, QObject *parent = nullptr);

    void setConfig(const S3Config &config) { m_client.setConfig(config); }
    const S3Config &config() const { return m_client.config(); }

    QString id() const override { return QStringLiteral("s3"); }
    qint64 chunkSize(qint64 fileSize) const override;
    void begin(const UploadSource &source, Done done) override;
    void resume(const UploadSource &source, const QJsonObject &state, Done done) override;
    void sendChunk(const QJsonObject &state, const UploadChunk &chunk, Done done) override;
    void finish(const UploadSource &source, const QJsonObject &state, Done done) override;
    void abort(const QJsonObject &state, Done done) override;
    void testConnection(Done done) override;
    void cancel() override { m_client.cancel(); }

private:
    void listParts(const S3UploadState &state, const QString &marker, QList<S3Part> found,
        std::function<void(const S3Response &, QList<S3Part>)> done);
    void verify(const UploadSource &source, const S3UploadState &state, const QByteArray &etag, Done done);
    CloudLocation locationOf(const QString &key) const;
    // Respostas sem rede também chegam depois de o método voltar (contrato do CloudDestination).
    void later(Done done, CloudResult result);

    S3Client m_client;
    Options m_options;
};

} // namespace fourclip
