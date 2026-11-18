#pragma once

#include "DriveConfig.h"
#include "LocalCleanup.h"
#include "S3Config.h"
#include "UploadJob.h"

#include <QString>

class QSettings;

namespace take {

class SecretStore;

// Envio para a nuvem: opções deste computador (QSettings), não do preset. O preset só pode
// escolher outro destino (etapa 3). O segredo do S3 fica no SecretStore; a conta do Google, no
// DriveAuth (refresh token no SecretStore).
struct CloudSettings
{
    static constexpr int DefaultDeleteLocalDays = 30;

    bool enabled = false;
    QString destinationId = QStringLiteral("s3");
    // O program sobe sempre que o envio está ligado; ISO e replay só com a opção.
    bool uploadIso = false;
    bool uploadReplay = false;
    bool onlyWhenNotStreaming = true;
    int bandwidthKbps = 0; // 0 = sem limite
    LocalCleanup::Rule deleteLocal {false, DefaultDeleteLocalDays};
    S3Config s3;
    DriveConfig drive;

    bool shouldUpload(UploadJob::Kind kind) const;
    qint64 bandwidthBytesPerSecond() const { return static_cast<qint64>(bandwidthKbps) * 1000 / 8; }
};

// Lê e grava o CloudSettings: chaves "cloud/…" no QSettings e o segredo do S3 no
// SecretStore ("cloud/s3/secret"), lido só ao carregar (o envio não espera o Keychain).
class CloudSettingsStore
{
public:
    static QString s3SecretKey() { return QStringLiteral("cloud/s3/secret"); }

    CloudSettingsStore(QSettings *settings, SecretStore *secrets);

    CloudSettings load() const;
    // Tudo menos o segredo (s3.secretKey é ignorado aqui).
    void save(const CloudSettings &settings);
    // Vazio apaga. false se o cofre recusou.
    bool saveS3Secret(const QString &secret);

private:
    QSettings *m_settings = nullptr;
    SecretStore *m_secrets = nullptr;
};

} // namespace take
