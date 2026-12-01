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
    const QMutexLocker locker(&m_lock);
    if (m_file.isOpen())
        m_file.flush();
}

bool LogFile::open()
{
    if (!QDir().mkpath(m_folder))
        return false;
    const QString base = QString::fromLatin1(FileName);
    LogFolder::rotate(m_folder, base, SessionsKept);
    m_file.setFileName(QDir(m_folder).filePath(base));
    return m_file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text);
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
    {
        const QMutexLocker locker(&m_lock);
        if (m_file.isOpen()) {
            m_file.write(formatLine(QDateTime::currentDateTime(), type, context.category, message).toUtf8());
            // Informação da libobs chega o tempo todo. Descarregar cada linha faz o Windows
            // inspecionar o arquivo na thread que logou (a da interface, quando é ela).
            const bool urgent = type == QtWarningMsg || type == QtCriticalMsg || type == QtFatalMsg;
            if (urgent || ++m_bufferedLines >= 32) {
                m_file.flush();
                m_bufferedLines = 0;
            }
        }
    }
    if (type == QtFatalMsg && m_onFatal)
        m_onFatal();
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
