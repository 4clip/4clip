#include "LogFile.h"

#include "LogFolder.h"

#include <QDateTime>
#include <QDir>

#include <atomic>
#include <utility>

namespace fourclip {

namespace {

std::atomic<LogFile *> g_installed {nullptr};
QtMessageHandler g_previous = nullptr;
// Depois de uma queda, quanto esperar por uma trava do log antes de desistir dele.
constexpr int CrashLockTimeoutMs = 200;

QChar levelLetter(QtMsgType type)
{
    switch (type) {
    case QtDebugMsg:
        return QLatin1Char('D');
    case QtInfoMsg:
        return QLatin1Char('I');
    case QtWarningMsg:
        return QLatin1Char('W');
    case QtCriticalMsg:
        return QLatin1Char('C');
    case QtFatalMsg:
        return QLatin1Char('F');
    }
    return QLatin1Char('?');
}

} // namespace

LogFile::LogFile(QString folder)
    : m_folder(std::move(folder))
{
}

LogFile::~LogFile()
{
    if (m_installed) {
        qInstallMessageHandler(g_previous);
        g_installed = nullptr;
    }
    stopWriter();
    flush();
}

bool LogFile::open()
{
    if (!QDir().mkpath(m_folder))
        return false;
    const QString base = QString::fromLatin1(FileName);
    LogFolder::rotate(m_folder, base, SessionsKept);
    m_file.setFileName(QDir(m_folder).filePath(base));
    if (!m_file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
        return false;
    m_open = true;
    m_writer = std::thread([this] { writeLoop(); });
    return true;
}

QString LogFile::path() const
{
    return m_file.fileName();
}

QString LogFile::formatLine(const QDateTime &when, QtMsgType type, const char *category, const QString &message)
{
    return QStringLiteral("%1 %2 %3: %4\n")
        .arg(when.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz")), levelLetter(type),
             QString::fromLatin1(category ? category : "default"), message);
}

void LogFile::write(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    if (m_open) {
        const QByteArray line = formatLine(QDateTime::currentDateTime(), type, context.category, message).toUtf8();
        const QMutexLocker locker(&m_queueLock);
        m_queue.append(line);
        m_queued.wakeOne();
    }
    if (type == QtFatalMsg) {
        flush(); // o Qt aborta logo depois: a fila inteira vai ao arquivo antes do minidump
        if (m_onFatal)
            m_onFatal();
    }
}

void LogFile::flush()
{
    const QMutexLocker locker(&m_fileLock);
    writeQueued();
}

// Lote por lote, logo que chega: flush entrega ao sistema (não força o disco), então numa queda
// do 4clip as últimas linhas antes dela, as que dizem o que aconteceu, já estão no arquivo.
void LogFile::writeLoop()
{
    for (;;) {
        {
            QMutexLocker locker(&m_queueLock);
            while (m_queue.isEmpty() && !m_stopping)
                m_queued.wait(&m_queueLock);
            if (m_queue.isEmpty())
                return; // parando, com a fila vazia
        }
        flush();
    }
}

void LogFile::stopWriter()
{
    if (!m_writer.joinable())
        return;
    {
        const QMutexLocker locker(&m_queueLock);
        m_stopping = true;
        m_queued.wakeOne();
    }
    m_writer.join();
}

// A fila é trocada com m_fileLock preso: dois que gravam ao mesmo tempo (a thread própria e um
// flush) escrevem os lotes na ordem em que saíram da fila.
void LogFile::writeQueued()
{
    QByteArray lines;
    {
        const QMutexLocker locker(&m_queueLock);
        lines.swap(m_queue);
    }
    writeLines(lines);
}

void LogFile::writeLines(const QByteArray &lines)
{
    if (lines.isEmpty() || !m_file.isOpen())
        return;
    m_file.write(lines);
    m_file.flush();
}

void LogFile::flushWithin(int timeoutMs)
{
    if (!m_fileLock.tryLock(timeoutMs))
        return;
    if (m_queueLock.tryLock(timeoutMs)) {
        const QByteArray lines = std::exchange(m_queue, {});
        m_queueLock.unlock();
        writeLines(lines);
    }
    m_fileLock.unlock();
}

void LogFile::flushInstalledAfterCrash()
{
    if (LogFile *log = g_installed.load())
        log->flushWithin(CrashLockTimeoutMs);
}

void LogFile::install()
{
    Q_ASSERT(!g_installed);
    g_installed = this;
    m_installed = true;
    g_previous = qInstallMessageHandler(handleMessage);
}

void LogFile::handleMessage(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
    if (LogFile *log = g_installed.load())
        log->write(type, context, message);
    if (g_previous)
        g_previous(type, context, message);
}

} // namespace fourclip
