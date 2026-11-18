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
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class QNetworkAccessManager;
class QSettings;

namespace take {

class CloudClock;
class GoogleAccountController;
class SecretStore;
class UploadQueueModel;

// Uma gravação fechada para enviar. `destinationId` vazio: o destino deste computador;
// "none": o preset pediu para não enviar.
struct UploadRequest
{
    QString filePath;
    UploadJob::Kind kind = UploadJob::Kind::Program;
    QString presetName;
    QString destinationId;
};

// Envio automático das gravações para a nuvem (App.cloudUpload). Compõe a fila persistente, o
// portão (transmissão no ar, pausa do operador), o limite de banda, os provedores e a limpeza
// local; recebe as gravações fechadas e o estado da transmissão do CloudUploadFeed. As regras
// de cada peça estão nelas; aqui a ligação, as opções deste computador e o que a tela chama.
class CloudUploadController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_MOC_INCLUDE("GoogleAccountController.h")
    Q_MOC_INCLUDE("UploadQueueModel.h")

    // Campos de CloudSettings::toMap (sem o segredo).
    Q_PROPERTY(QVariantMap settings READ settingsMap NOTIFY settingsChanged)
    Q_PROPERTY(bool hasS3Secret READ hasS3Secret NOTIFY settingsChanged)
    // "ready" | "disabled" | "paused" (operador) | "streaming" (esperando a transmissão parar).
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(bool paused READ paused NOTIFY statusChanged)
    // O que falta no destino escolhido (traduzido); vazio quando está pronto.
    Q_PROPERTY(QString destinationProblem READ destinationProblem NOTIFY statusChanged)
    // Testar conexão em andamento; a resposta chega por connectionTested.
    Q_PROPERTY(bool testing READ testing NOTIFY testingChanged)
    Q_PROPERTY(take::UploadQueueModel *uploads READ uploads CONSTANT)
    Q_PROPERTY(take::GoogleAccountController *google READ google CONSTANT)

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
    QVariantMap settingsMap() const { return m_settings.toMap(); }
    // Grava (menos o segredo) e aplica na hora.
    void setSettings(const CloudSettings &settings);
    // Vazio apaga. false se o cofre recusou.
    bool setS3Secret(const QString &secret);
    bool hasS3Secret() const { return !m_settings.s3.secretKey.isEmpty(); }

    // Uma gravação fechada. false se o envio está desligado, o tipo não sobe, o destino não
    // está pronto (ou o preset pediu "none"), o arquivo não existe ou já está na fila.
    bool enqueue(const UploadRequest &request);
    bool enqueue(const QString &filePath, UploadJob::Kind kind, const QString &presetName);
    void setStreaming(bool streaming);

    QString status() const;
    bool paused() const { return m_gate.isPaused(); }
    QString destinationProblem() const { return destinationProblem(m_settings.destinationId); }
    // Vazio quando o destino `id` tem o que precisa para enviar.
    QString destinationProblem(const QString &id) const;
    bool testing() const { return m_testing; }

    // Troca os campos presentes em `fields` (os de CloudSettings::toMap).
    Q_INVOKABLE void update(const QVariantMap &fields);
    // Guarda o segredo do S3 no cofre do sistema. false se o cofre recusou.
    Q_INVOKABLE bool saveS3Secret(const QString &secret);
    // Pasta do Drive escolhida (e o Drive passa a ser o destino).
    Q_INVOKABLE void chooseDriveFolder(const QString &id, const QString &name);
    Q_INVOKABLE void retry(const QString &jobId);
    Q_INVOKABLE void remove(const QString &jobId);
    // Pausa tudo até retomar (ou fechar o Take): o envio em andamento para onde está.
    Q_INVOKABLE void pause() { m_gate.setPaused(true); }
    Q_INVOKABLE void resume() { m_gate.setPaused(false); }
    // Confere o destino escolhido; a resposta chega por connectionTested.
    Q_INVOKABLE void testConnection();
    void retranslate();

    UploadQueue *queue() { return &m_queue; }
    UploadQueueModel *uploads() const { return m_uploads; }
    GoogleAccountController *google() const { return m_google; }
    // Conta do Google (conectar, desconectar) e as pastas do Drive para escolher o destino.
    DriveAuth *googleAccount() { return &m_googleAccount; }
    DriveFolders *driveFolders() { return &m_driveFolders; }
    const UploadGate *gate() const { return &m_gate; }
    // Apaga as cópias locais vencidas agora (a agenda de hora em hora chama isto).
    int cleanUpLocalCopies();

signals:
    void settingsChanged();
    void statusChanged();
    void testingChanged();
    void uploaded(const QString &jobId);
    void uploadFailed(const QString &jobId);
    void connectionTested(bool ok, const QString &message);
    // Aviso curto para a tela (App.notice): enviado, ou desistiu de enviar.
    void notice(const QString &message);

private:
    QString resolveDestination(const QString &requested) const;
    void applySettings();
    void scheduleCleanup();
    void setTesting(bool testing);
    void onUploaded(const UploadJob &job);
    void onFailed(const UploadJob &job);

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
    UploadQueueModel *m_uploads = nullptr;
    GoogleAccountController *m_google = nullptr;
    bool m_testing = false;
};

} // namespace take
