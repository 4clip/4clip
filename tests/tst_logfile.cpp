#include "LogFile.h"
#include "LogFolder.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QLoggingCategory>
#include <QTemporaryDir>
#include <QTest>
#include <QThread>

using namespace fourclip;

Q_LOGGING_CATEGORY(lcLogFileTest, "fourclip.test", QtInfoMsg)

namespace {

QString readAll(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(file.readAll());
}

void writeFile(const QString &path, const QByteArray &content)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(content);
}

} // namespace

class TestLogFile : public QObject
{
    Q_OBJECT

private slots:
    // Informação também vai ao arquivo logo, pela thread que grava, sem quem logou esperar o
    // disco: numa queda, a última linha antes dela fica.
    void infoLineReachesTheFileWithoutAFlush()
    {
        QTemporaryDir dir;
        LogFile log(dir.path());
        QVERIFY(log.open());
        log.write(QtInfoMsg, QMessageLogContext(), QStringLiteral("antes da queda"));
        QTRY_VERIFY(readAll(log.path()).contains(QStringLiteral("antes da queda")));
    }

    void flushPutsTheQueueInTheFileNow()
    {
        QTemporaryDir dir;
        LogFile log(dir.path());
        QVERIFY(log.open());
        log.write(QtInfoMsg, QMessageLogContext(), QStringLiteral("na fila"));
        log.flush();
        QVERIFY(readAll(log.path()).contains(QStringLiteral("na fila")));
    }

    // Threads de vídeo e áudio da libobs logando junto com a interface: nenhuma linha some nem
    // sai misturada com outra.
    void manyThreadsLogWholeLines()
    {
        constexpr int Threads = 4;
        constexpr int LinesEach = 500;
        QTemporaryDir dir;
        LogFile log(dir.path());
        QVERIFY(log.open());
        QList<QThread *> writers;
        for (int thread = 0; thread < Threads; ++thread) {
            writers.append(QThread::create([&log, thread] {
                for (int line = 0; line < LinesEach; ++line)
                    log.write(QtWarningMsg, QMessageLogContext(),
                              QStringLiteral("thread %1 linha %2").arg(thread).arg(line));
            }));
            writers.last()->start();
        }
        for (QThread *writer : std::as_const(writers)) {
            QVERIFY(writer->wait(10000));
            delete writer;
        }
        log.flush();
        const QStringList lines = readAll(log.path()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        QCOMPARE(lines.size(), Threads * LinesEach);
        for (const QString &line : lines)
            QVERIFY2(line.contains(QStringLiteral(" W default: thread ")), qPrintable(line));
    }

    // Sem arquivo aberto (pasta sem escrita), as mensagens não se acumulam na memória.
    void closedLogIgnoresMessages()
    {
        QTemporaryDir dir;
        LogFile log(dir.path());
        log.write(QtWarningMsg, QMessageLogContext(), QStringLiteral("sem arquivo"));
        log.flush();
        QVERIFY(log.path().isEmpty());
    }

    void formatsLevelCategoryAndMessage()
    {
        const QDateTime when(QDate(2026, 11, 30), QTime(14, 3, 22, 123));
        QCOMPARE(LogFile::formatLine(when, QtWarningMsg, "fourclip.engine", QStringLiteral("câmera caiu")),
                 QStringLiteral("2026-11-30 14:03:22.123 W fourclip.engine: câmera caiu\n"));
        QCOMPARE(LogFile::formatLine(when, QtInfoMsg, nullptr, QStringLiteral("x")),
                 QStringLiteral("2026-11-30 14:03:22.123 I default: x\n"));
    }

    // Cada sessão abre um arquivo novo e a anterior vira 4clip.1.log.
    void newSessionKeepsThePreviousOne()
    {
        QTemporaryDir dir;
        const QString folder = dir.filePath(QStringLiteral("logs"));
        {
            LogFile first(folder);
            QVERIFY(first.open());
            first.write(QtInfoMsg, QMessageLogContext(), QStringLiteral("primeira"));
        }
        QString current;
        {
            LogFile second(folder);
            QVERIFY(second.open());
            second.write(QtInfoMsg, QMessageLogContext(), QStringLiteral("segunda"));
            current = second.path();
        }

        // A sessão que fecha grava o que ainda estava na fila.
        QVERIFY(readAll(current).contains(QStringLiteral("segunda")));
        QVERIFY(!readAll(current).contains(QStringLiteral("primeira")));
        QVERIFY(readAll(QDir(folder).filePath(QStringLiteral("4clip.1.log"))).contains(QStringLiteral("primeira")));
    }

    void rotationKeepsOnlyTheNewestSessions()
    {
        QTemporaryDir dir;
        const QDir folder(dir.path());
        for (int session = 0; session < LogFile::SessionsKept + 3; ++session) {
            LogFolder::rotate(dir.path(), QStringLiteral("4clip.log"), LogFile::SessionsKept);
            writeFile(folder.filePath(QStringLiteral("4clip.log")), QByteArray::number(session));
        }
        const QStringList logs = folder.entryList({QStringLiteral("4clip*.log")}, QDir::Files);
        QCOMPARE(logs.size(), LogFile::SessionsKept);
        // O mais velho que ficou é o da sessão 3 (8 sessões, 5 guardadas).
        QCOMPARE(readAll(folder.filePath(QStringLiteral("4clip.4.log"))), QStringLiteral("3"));
        QCOMPARE(readAll(folder.filePath(QStringLiteral("4clip.log"))), QStringLiteral("7"));
    }

    void keepNewestRemovesOlderMatchesOnly()
    {
        QTemporaryDir dir;
        const QDir folder(dir.path());
        const QDateTime base = QDateTime::currentDateTime().addDays(-1);
        for (int index = 0; index < 4; ++index) {
            const QString path = folder.filePath(QStringLiteral("4clip-crash-%1.dmp").arg(index));
            writeFile(path, "dump");
            QFile file(path);
            QVERIFY(file.open(QIODevice::ReadWrite));
            QVERIFY(file.setFileTime(base.addSecs(index * 60), QFileDevice::FileModificationTime));
        }
        writeFile(folder.filePath(QStringLiteral("4clip.log")), "log");

        LogFolder::keepNewest(dir.path(), QStringLiteral("4clip-crash-*.dmp"), 2);

        QCOMPARE(folder.entryList({QStringLiteral("*.dmp")}, QDir::Files, QDir::Name),
                 (QStringList{QStringLiteral("4clip-crash-2.dmp"), QStringLiteral("4clip-crash-3.dmp")}));
        QVERIFY(folder.exists(QStringLiteral("4clip.log")));
    }

    // Mensagem fatal: grava a fila e a linha antes de chamar o minidump.
    void fatalMessageWritesThenCallsTheHook()
    {
        QTemporaryDir dir;
        LogFile log(dir.path());
        QVERIFY(log.open());
        QString seenWhenHooked;
        log.setFatalHook([&] { seenWhenHooked = readAll(log.path()); });

        log.write(QtWarningMsg, QMessageLogContext(), QStringLiteral("aviso"));
        QVERIFY(seenWhenHooked.isEmpty());
        log.write(QtFatalMsg, QMessageLogContext(), QStringLiteral("sem memória"));
        // A fila inteira já está no arquivo quando o minidump é gravado, a linha fatal por último.
        QVERIFY(seenWhenHooked.contains(QStringLiteral("W default: aviso")));
        QVERIFY(seenWhenHooked.contains(QStringLiteral("F default: sem memória")));
    }

    void installedLogReceivesQtMessagesUntilDestroyed()
    {
        QTemporaryDir dir;
        QString path;
        {
            LogFile log(dir.path());
            QVERIFY(log.open());
            log.install();
            path = log.path();
            qCWarning(lcLogFileTest) << "chegou";
        }
        qCWarning(lcLogFileTest) << "depois";
        const QString content = readAll(path);
        QVERIFY(content.contains(QStringLiteral("W fourclip.test: chegou")));
        QVERIFY(!content.contains(QStringLiteral("depois")));
    }
};

QTEST_GUILESS_MAIN(TestLogFile)
#include "tst_logfile.moc"
