#pragma once

#include "UploadJob.h"
#include "UploadRunner.h"

#include <QHash>
#include <QObject>

namespace take {

class BandwidthLimiter;
class CloudClock;
class CloudDestination;
class UploadGate;
class UploadQueue;

// Tira da fila um arquivo por vez quando o UploadGate deixa, e decide o que acontece depois de
// cada envio: confirmado, nova tentativa com espera crescente (30 s, 2 min, 10 min…), recomeço
// quando a sessão some no provedor, ou falha clara. Fecha o portão (transmissão no ar) e o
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
        BandwidthLimiter *limiter = nullptr;
    };

    explicit UploadDispatcher(const Dependencies &dependencies, QObject *parent = nullptr);

    // Provedor pelo id (CloudDestination::id). Não é dono.
    void addDestination(CloudDestination *destination);
    CloudDestination *destination(const QString &id) const { return m_destinations.value(id); }

    QString currentJobId() const { return m_runner.jobId(); }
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
    void markFailed(UploadJob &job, const QString &error);
    void pauseCurrent();
    void scheduleWakeUp();
    void kickLater();

    UploadQueue *m_queue = nullptr;
    UploadGate *m_gate = nullptr;
    CloudClock *m_clock = nullptr;
    UploadRunner m_runner;
    QHash<QString, CloudDestination *> m_destinations;
    QDateTime m_wakeUpAt; // tentativa agendada mais próxima (uma espera por horário)
};

} // namespace take
