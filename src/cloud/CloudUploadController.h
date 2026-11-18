#pragma once

#include "BandwidthLimiter.h"
#include "CloudSettings.h"
#include "DriveAuth.h"
#include "DriveDestination.h"
#include "DriveFolders.h"
#include "LocalCleanup.h"
#include "S3Destination.h"
#include "UploadDispatcher.h"
#include "UploadGate.h"
#include "UploadQueue.h"

#include <QObject>
#include <QtQml/qqmlregistration.h>

class QNetworkAccessManager;
class QSettings;

namespace take {

class CloudClock;
class SecretStore;

// Envio automático das gravações para a nuvem (raiz da área, futuro App.cloudUpload).
// Compõe a fila persistente, o portão (transmissão no ar), o limite de banda, os provedores e
// a limpeza local; recebe as gravações fechadas e o estado da transmissão de quem o compõe.
// As regras de cada peça estão nelas; aqui só a ligação e as opções deste computador.
class CloudUploadController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

public:
    // A limpeza local roda ao abrir e depois de hora em hora.
    static constexpr qint64 CleanupIntervalMs = 60 * 60 * 1000;

    struct Dependencies
    {
        QSettings *settings = nullptr;
        SecretStore *secrets = nullptr;
        QNetworkAccessManager *network = nullptr;
        CloudClock *clock = nullptr;
        QString queueFile; // vazio: fila só na memória
        S3Destination::Options s3Options {};
        // Google Drive: identidade do app (build/ambiente), endereços e o navegador (injetáveis).
        GoogleAppCredentials googleApp = GoogleAppCredentials::fromBuild();
        GoogleEndpoints google = GoogleEndpoints::production();
        DriveAuth::OpenBrowser openBrowser {};
        DriveDestination::Options driveOptions {};
    };

    explicit CloudUploadController(const Dependencies &dependencies, QObject *parent = nullptr);

    const CloudSettings &settings() const { return m_settings; }
    // Grava (menos o segredo) e aplica na hora.
    void setSettings(const CloudSettings &settings);
    // Vazio apaga. false se o cofre recusou.
    bool setS3Secret(const QString &secret);

    // Uma gravação fechada (parte da gravação dividida, fim, ISO, replay). false se o envio
    // está desligado, o tipo não sobe, o arquivo não existe ou já está na fila.
    bool enqueue(const QString &filePath, UploadJob::Kind kind, const QString &presetName);
    void setStreaming(bool streaming);

    Q_INVOKABLE void retry(const QString &jobId);
    Q_INVOKABLE void remove(const QString &jobId);
    // Confere o destino escolhido; a resposta chega por connectionTested.
    Q_INVOKABLE void testConnection();

    UploadQueue *queue() { return &m_queue; }
    // Conta do Google (conectar, desconectar) e as pastas do Drive para escolher o destino.
    DriveAuth *googleAccount() { return &m_googleAccount; }
    DriveFolders *driveFolders() { return &m_driveFolders; }
    const UploadGate *gate() const { return &m_gate; }
    // Apaga as cópias locais vencidas agora (a agenda de hora em hora chama isto).
    int cleanUpLocalCopies();

signals:
    void uploaded(const QString &jobId);
    void uploadFailed(const QString &jobId);
    void connectionTested(bool ok, const QString &message);

private:
    void applySettings();
    void scheduleCleanup();

    CloudClock *m_clock = nullptr;
    CloudSettingsStore m_store;
    CloudSettings m_settings;
    UploadQueue m_queue;
    UploadGate m_gate;
    BandwidthLimiter m_limiter;
    S3Destination m_s3;
    DriveAuth m_googleAccount;
    DriveDestination m_drive;
    DriveFolders m_driveFolders;
    UploadDispatcher m_dispatcher;
    LocalCleanup m_cleanup;
};

} // namespace take
