#pragma once

#include "UploadJob.h"
#include "UploadRunner.h"

#include <QHash>
#include <QObject>

#include <functional>

namespace fourclip {

class CloudClock;
class CloudDestination;
class UploadGate;
class UploadQueue;

// Tira da fila um arquivo por vez quando o UploadGate deixa, e decide o que acontece depois de
// cada envio: confirmado, nova tentativa com espera crescente (30 s, 2 min, 10 min…; o envio
// que avança zera a conta), recomeço do zero quando a sessão some ou a conferência não bate
// (poucos, e o segundo já espera), ou falha clara. Fecha o portão (transmissão no ar) e o
// envio em andamento pausa na hora; abre e ele retoma de onde parou.
class UploadDispatcher : public QObject
{
    Q_OBJECT

public:
    struct Dependencies
    {
        UploadQueue *queue = nullptr;
        UploadGate *gate = nullptr;
        CloudClock *clock = nullptr;
        // O destino tem o que precisa para enviar (credencial, conta, pasta). Vazio: sempre.
        // Arquivos de um destino que não está pronto esperam na fila, sem gastar tentativas.
        std::function<bool(const QString &destinationId)> destinationReady;
    };

    explicit UploadDispatcher(const Dependencies &dependencies, QObject *parent = nullptr);

    // Provedor pelo id (CloudDestination::id). Não é dono.
    void addDestination(CloudDestination *destination);

    // Começa o próximo, se o portão deixa e nada está enviando.
    void kick();
    // "Tentar de novo" do operador: falhou ou está esperando → pendente agora, tentativas zeradas.
    void retry(const QString &jobId);
    // Tira da fila; se está enviando, para e desiste da sessão no provedor.
    void remove(const QString &jobId);

signals:
    void uploaded(const UploadJob &job);
    void failed(const UploadJob &job);

private:
    void onGateChanged();
    void onProgress(UploadJob job);
    void onFinished(UploadJob job, const CloudResult &result);
    void markUploaded(UploadJob &job, const CloudLocation &location);
    void scheduleRetry(UploadJob &job, const CloudResult &result);
    void scheduleRestart(UploadJob &job, const CloudResult &result);
    void waitFor(UploadJob &job, const CloudResult &result, qint64 delayMs);
    void markFailed(UploadJob &job, const CloudMessage &error);
    void pauseCurrent();
    void scheduleWakeUp();
    void kickLater();

    UploadQueue *m_queue = nullptr;
    UploadGate *m_gate = nullptr;
    CloudClock *m_clock = nullptr;
    std::function<bool(const QString &)> m_destinationReady;
    UploadRunner m_runner;
    QHash<QString, CloudDestination *> m_destinations;
    // Tentativa agendada mais próxima (uma espera por horário). Limpo quando a espera dispara:
    // o timer pode chegar um pouco antes da hora, e aí a espera é agendada de novo.
    QDateTime m_wakeUpAt;
};

} // namespace fourclip
