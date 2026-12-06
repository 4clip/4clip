#pragma once

#include <QByteArray>
#include <QFile>
#include <QMutex>
#include <QString>
#include <QWaitCondition>
#include <QtGlobal>

#include <atomic>
#include <functional>
#include <thread>

class QDateTime;

namespace fourclip {

// Log do 4clip em arquivo, na pasta de logs (LogFolder). No Windows o 4clip é um app de janela e
// o stderr não vai para lugar nenhum: sem este arquivo, uma queda no culto não deixa rastro.
//
// Cada sessão começa um 4clip.log novo; as anteriores viram 4clip.1.log, 4clip.2.log... e só as
// SessionsKept mais novas ficam. Quem loga (a thread da interface, as threads de vídeo e áudio da
// libobs) só formata a linha e a põe na fila; uma thread própria grava e descarrega cada lote
// logo em seguida. Antes, cada linha era gravada e descarregada sob uma trava na própria thread
// de quem logava, e uma rajada de avisos da libobs fazia a de vídeo esperar o disco. Numa
// mensagem fatal a fila inteira vai ao arquivo antes do minidump; numa queda (CrashDump), depois.
class LogFile
{
public:
    static constexpr int SessionsKept = 5;
    static constexpr auto FileName = "4clip.log";

    // Chamado depois de gravar uma mensagem fatal (qFatal), antes de o Qt abortar: o minidump.
    using FatalHook = std::function<void()>;

    explicit LogFile(QString folder);
    ~LogFile();

    LogFile(const LogFile &) = delete;
    LogFile &operator=(const LogFile &) = delete;

    // Gira as sessões antigas, abre o arquivo novo e liga a thread que grava. false se a pasta
    // não aceita escrita (aí as mensagens não vão a arquivo nenhum).
    bool open();
    QString path() const;

    void write(QtMsgType type, const QMessageLogContext &context, const QString &message);
    // Grava agora, nesta thread, tudo o que está na fila.
    void flush();
    void setFatalHook(FatalHook hook) { m_onFatal = std::move(hook); }

    // Passa a receber as mensagens do Qt, sem tirar o tratador de antes (stderr, depurador).
    // Uma instância por vez; o destrutor devolve o tratador anterior.
    void install();
    // Depois do minidump de uma queda: grava o que ficou na fila do log instalado, sem esperar
    // para sempre por uma trava que a thread que caiu pode estar segurando.
    static void flushInstalledAfterCrash();

    // "2026-11-30 14:03:22.123 W fourclip.engine: mensagem"
    static QString formatLine(const QDateTime &when, QtMsgType type, const char *category, const QString &message);

private:
    static void handleMessage(QtMsgType type, const QMessageLogContext &context, const QString &message);

    void writeLoop();
    void stopWriter();
    void writeQueued(); // com m_fileLock preso
    void writeLines(const QByteArray &lines);
    void flushWithin(int timeoutMs);

    QString m_folder;
    QFile m_file;
    QMutex m_fileLock;  // quem grava no arquivo, um por vez e na ordem da fila
    QMutex m_queueLock; // só a fila: quem loga nunca espera o disco
    QWaitCondition m_queued;
    QByteArray m_queue;
    bool m_stopping = false;
    std::atomic_bool m_open = false;
    std::thread m_writer;
    FatalHook m_onFatal;
    bool m_installed = false;
};

} // namespace fourclip
