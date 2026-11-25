#pragma once

#include "CloudDestination.h"
#include "DriveClient.h"
#include "DriveConfig.h"
#include "DriveUploadState.h"
#include "FileDigest.h"
#include "GoogleApp.h"

#include <QObject>

namespace fourclip {

// Destino Google Drive com envio resumable: abre a sessão (POST uploadType=resumable), envia
// pedaços múltiplos de 256 KiB (PUT com Content-Range; 308 + Range diz o que chegou), retoma
// perguntando "bytes */total" e recomeça quando a sessão expira. No fim confere tamanho e
// md5Checksum do arquivo criado contra o MD5 local, e devolve o webViewLink. cancel() só derruba
// o envio; testar conexão e desistir de uma sessão seguem.
class DriveDestination : public QObject, public CloudDestination
{
    Q_OBJECT

public:
    // O Drive só aceita pedaços (menos o último) em múltiplos de 256 KiB.
    static constexpr qint64 ChunkAlignment = 256 * 1024;
    static constexpr qint64 DefaultChunkSize = 32 * ChunkAlignment; // 8 MiB

    struct Options
    {
        qint64 chunkSize = DefaultChunkSize; // arredondado para múltiplo de ChunkAlignment
    };

    struct Dependencies
    {
        QNetworkAccessManager *network = nullptr;
        AccessTokenSource *tokens = nullptr;
        GoogleEndpoints endpoints;
        CloudClock *clock = nullptr;         // com o limiter: ritmo do envio
        BandwidthLimiter *limiter = nullptr; // vazio: sem limite
        Options options {};
    };

    explicit DriveDestination(const Dependencies &dependencies, QObject *parent = nullptr);

    void setConfig(const DriveConfig &config) { m_config = config; }
    const DriveConfig &config() const { return m_config; }

    QString id() const override { return QStringLiteral("drive"); }
    qint64 chunkSize(qint64 fileSize) const override;
    void begin(const UploadSource &source, Done done) override;
    void resume(const UploadSource &source, const QJsonObject &state, Done done) override;
    void sendChunk(const QJsonObject &state, const UploadChunk &chunk, Done done) override;
    void finish(const UploadSource &source, const QJsonObject &state, Done done) override;
    void abort(const QJsonObject &state, Done done) override;
    void testConnection(Done done) override;
    void cancel() override;

private:
    CloudMessage problem() const;
    QUrl apiUrl(const QString &path, const QString &fields) const;
    void queryStatus(const DriveUploadState &state, Done done);
    void verify(const UploadSource &source, const QString &fileId, Done done);
    void compareWithLocal(const UploadSource &source, const QJsonObject &remote, Done done);
    void discardRemote(const QString &fileId);
    CloudLocation locationOf(const QJsonObject &remote) const;
    void later(Done done, CloudResult result);

    DriveClient m_client;
    FileDigest m_digest;
    AccessTokenSource *m_tokens = nullptr;
    GoogleEndpoints m_endpoints;
    Options m_options;
    DriveConfig m_config;
    Done m_comparing; // esperando o MD5 local (cancel() responde por ele)
};

} // namespace fourclip
