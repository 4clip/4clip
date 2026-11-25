#pragma once

#include "LocalCleanup.h"
#include "UploadDispatcher.h"
#include "UploadGate.h"
#include "UploadQueue.h"

#include <QObject>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class CloudClock;
class CloudSettingsController;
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

// A fila de envio para a nuvem (App.cloudUpload). Recebe as gravações fechadas e o estado da
// transmissão (CloudUploadFeed), guarda a fila em disco, sobe um arquivo por vez quando o
// portão deixa e apaga as cópias locais vencidas. As opções e os destinos vêm do
// CloudSettingsController; as regras de cada peça estão nelas, aqui só a ligação.
class CloudUploadController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_MOC_INCLUDE("UploadQueueModel.h")

    // "ready" | "disabled" | "paused" (operador) | "streaming" (esperando a transmissão parar).
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(bool paused READ paused NOTIFY pausedChanged)
    Q_PROPERTY(fourclip::UploadQueueModel *uploads READ uploads CONSTANT)

public:
    // A limpeza local roda ao abrir e depois de hora em hora.
    static constexpr qint64 CleanupIntervalMs = 60 * 60 * 1000;

    struct Dependencies
    {
        CloudSettingsController *settings = nullptr;
        CloudClock *clock = nullptr;
        QString queueFile; // vazio: fila só na memória
    };

    explicit CloudUploadController(const Dependencies &dependencies, QObject *parent = nullptr);

    // Uma gravação fechada. false se o envio está desligado, o tipo não sobe, o destino não
    // está pronto (ou o preset pediu "none"), o arquivo não existe ou já está na fila.
    bool enqueue(const UploadRequest &request);
    void setStreaming(bool streaming);

    QString status() const;
    bool paused() const { return m_gate.isPaused(); }
    UploadQueueModel *uploads() const { return m_uploads; }

    Q_INVOKABLE void retry(const QString &jobId);
    Q_INVOKABLE void remove(const QString &jobId);
    // Pausa tudo até retomar (ou fechar o 4clip): o envio em andamento para onde está.
    Q_INVOKABLE void pause();
    Q_INVOKABLE void resume();
    // Apaga as cópias locais vencidas agora (a agenda de hora em hora chama isto).
    int cleanUpLocalCopies();
    void retranslate();

signals:
    void statusChanged();
    void pausedChanged();
    void uploaded(const fourclip::UploadJob &job);
    void uploadFailed(const fourclip::UploadJob &job);
    // Aviso curto para a tela (App.notice): enviado, ou desistiu de enviar.
    void notice(const QString &message);

private:
    void applySettings();
    void setPaused(bool paused);
    void scheduleCleanup();
    void onUploaded(const UploadJob &job);
    void onFailed(const UploadJob &job);

    QPointer<CloudSettingsController> m_settings;
    CloudClock *m_clock = nullptr;
    UploadQueue m_queue;
    UploadGate m_gate;
    UploadDispatcher m_dispatcher;
    LocalCleanup m_cleanup;
    UploadQueueModel *m_uploads = nullptr;
};

} // namespace fourclip
