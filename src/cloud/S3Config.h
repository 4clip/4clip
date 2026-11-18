#pragma once

#include <QDateTime>
#include <QString>
#include <QUrl>
#include <QVariantMap>

namespace take {

// Destino S3 e compatíveis (AWS S3, Backblaze B2, Cloudflare R2, Wasabi, MinIO).
// O segredo nunca vai para o QSettings: fica no SecretStore e só entra aqui na memória.
struct S3Config
{
    // Endereço do balde: no caminho (https://host/balde/chave) ou no nome do servidor
    // (https://balde.host/chave). Automático: no nome só na AWS com balde sem pontos.
    enum class Addressing { Auto, Path, VirtualHost };

    QString endpoint; // vazio: AWS pela região (https://s3.<região>.amazonaws.com)
    QString bucket;
    QString region;   // vazio: us-east-1
    QString prefix = QStringLiteral("{preset}/{data}");
    QString accessKey;
    QString secretKey; // só em memória
    Addressing addressing = Addressing::Auto;

    bool operator==(const S3Config &) const = default;

    QString effectiveRegion() const;
    QUrl endpointUrl() const;
    bool usesPathStyle() const;
    // URL do objeto (`key` vazio: o próprio balde).
    QUrl objectUrl(const QString &key) const;
    // Chave do arquivo: prefixo com {preset} e {data} (aaaa-mm-dd) trocados, mais o nome.
    QString objectKey(const QString &fileName, const QString &presetName, const QDateTime &recordedAt) const;
    // O que falta para enviar (texto para a tela); vazio quando está completo.
    QString problem() const;

    // Sem o segredo. Chaves: endpoint, bucket, region, prefix, accessKey, addressing.
    QVariantMap toMap() const;
    static S3Config fromMap(const QVariantMap &map);
};

} // namespace take
