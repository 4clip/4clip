#pragma once

#include "CloudDestination.h"
#include "FileChunkReader.h"
#include "UploadJob.h"

#include <QDateTime>
#include <QObject>

namespace fourclip {

// Leva um arquivo da fila até o provedor: abre ou retoma a sessão, lê cada pedaço fora da
// thread da interface, envia (o limite de banda vale no fio, no cliente do provedor) e, no fim,
// confere que o arquivo local não mudou durante o envio, conclui e confere o que ficou lá. Um
// arquivo por vez. Não decide tentativas: isso é do UploadDispatcher.
class UploadRunner : public QObject
{
    Q_OBJECT

public:
    explicit UploadRunner(QObject *parent = nullptr);

    bool isRunning() const { return m_running; }
    QString jobId() const { return m_running ? m_job.id : QString(); }

    void start(const UploadJob &job, CloudDestination *destination);
    // Para agora (pedido em andamento abortado) e devolve o arquivo com o que já foi confirmado.
    // Nenhum sinal sai deste envio depois disso.
    UploadJob stop();

signals:
    // Mais um pedaço confirmado (bytesSent e resumeState atualizados).
    void progressed(const UploadJob &job);
    // Terminou: Ok (location preenchido) ou o motivo de ter parado.
    void finished(const UploadJob &job, const CloudResult &result);

private:
    bool checkFile();
    // O arquivo mudou desde o começo deste envio (a gravação ainda escrevia o fim dele).
    bool fileChanged() const;
    void restartChangedFile();
    void open();
    void accept(const CloudResult &result);
    void sendNext();
    void readChunk(qint64 length);
    void sendChunk(const UploadChunk &chunk);
    void complete();
    void end(const CloudResult &result);
    // Resposta que ainda vale (não chegou depois de um stop()).
    CloudDestination::Done guarded(std::function<void(const CloudResult &)> next);

    FileChunkReader m_reader;
    CloudDestination *m_destination = nullptr;
    UploadJob m_job;
    QDateTime m_modifiedAt; // do arquivo, ao começar este envio
    bool m_running = false;
    quint64 m_generation = 0;
};

} // namespace fourclip
