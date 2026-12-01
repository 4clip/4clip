#pragma once

#include <QFile>
#include <QMutex>
#include <QString>
#include <QtGlobal>

#include <functional>

class QDateTime;

namespace fourclip {

// Log do 4clip em arquivo, na pasta de logs (LogFolder). No Windows o 4clip é um app de janela e
// o stderr não vai para lugar nenhum: sem este arquivo, uma queda no culto não deixa rastro.
//
// Cada sessão começa um 4clip.log novo; as anteriores viram 4clip.1.log, 4clip.2.log... e só as
// SessionsKept mais novas ficam. Aviso, erro e fatal vão para o disco na hora (a última linha
// antes de uma queda). Informação e depuração ficam no buffer e saem em lote: descarregar cada
// linha trava a thread que logou, e no Windows o Defender ainda inspeciona o arquivo.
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

    // Gira as sessões antigas e abre o arquivo novo. false se a pasta não aceita escrita.
    bool open();
    QString path() const;

    void write(QtMsgType type, const QMessageLogContext &context, const QString &message);
    void setFatalHook(FatalHook hook) { m_onFatal = std::move(hook); }

    // Passa a receber as mensagens do Qt, sem tirar o tratador de antes (stderr, depurador).
    // Uma instância por vez; o destrutor devolve o tratador anterior.
    void install();

    // "2026-11-30 14:03:22.123 W fourclip.engine: mensagem"
    static QString formatLine(const QDateTime &when, QtMsgType type, const char *category, const QString &message);

private:
    static void handleMessage(QtMsgType type, const QMessageLogContext &context, const QString &message);

    QString m_folder;
    QFile m_file;
    QMutex m_lock;
    FatalHook m_onFatal;
    bool m_installed = false;
    int m_bufferedLines = 0; // informação e depuração ainda não descarregadas
};

} // namespace fourclip
