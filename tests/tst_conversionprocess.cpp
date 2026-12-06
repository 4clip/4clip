#include "ConversionProcess.h"

#include <QElapsedTimer>
#include <QFileInfo>
#include <QTest>

#include <atomic>

using namespace fourclip;

namespace {

const std::atomic_bool NeverCanceled {false};
const std::atomic_bool AlreadyCanceled {true};

} // namespace

// O programa externo das conversões de Slides: entrada fechada, andamento pela saída padrão e
// tempo-limite contado desde o último sinal de vida. Os casos com processo usam o /bin/sh (no
// Windows, só a leitura das linhas roda).
class TestConversionProcess : public QObject
{
    Q_OBJECT

private:
    struct Run
    {
        SlideConverter::Result result;
        QList<int> done; // feitos de cada linha de andamento, em ordem
        int total = 0; // total da última linha
    };

    static Run runShell(const QString &script, std::chrono::milliseconds timeout,
        const std::atomic_bool &canceled = NeverCanceled)
    {
        Run run;
        SlideConverter::Job job;
        job.timeout = timeout;
        job.canceled = &canceled;
        job.progress = [&run](int done, int total) {
            run.done.append(done);
            run.total = total;
        };
        run.result = ConversionProcess::run({QStringLiteral("/bin/sh"), {QStringLiteral("-c"), script}}, job);
        return run;
    }

    static bool hasShell() { return QFileInfo::exists(QStringLiteral("/bin/sh")); }

private slots:
    void readsProgressLines_data()
    {
        QTest::addColumn<QByteArray>("line");
        QTest::addColumn<bool>("valid");
        QTest::addColumn<int>("done");
        QTest::addColumn<int>("total");
        QTest::newRow("windows") << QByteArray("progress 3 40\r\n") << true << 3 << 40;
        QTest::newRow("unix") << QByteArray("progress 40 40\n") << true << 40 << 40;
        QTest::newRow("sem quebra") << QByteArray("progress 1 2") << true << 1 << 2;
        QTest::newRow("feitos > total") << QByteArray("progress 41 40\n") << false << 0 << 0;
        QTest::newRow("negativo") << QByteArray("progress -1 40\n") << false << 0 << 0;
        QTest::newRow("não número") << QByteArray("progress x 40\n") << false << 0 << 0;
        QTest::newRow("faltando") << QByteArray("progress 3\n") << false << 0 << 0;
        QTest::newRow("outra linha") << QByteArray("convert a.pptx -> a.pdf using filter\n") << false << 0 << 0;
        QTest::newRow("vazia") << QByteArray("\n") << false << 0 << 0;
    }

    void readsProgressLines()
    {
        QFETCH(QByteArray, line);
        QFETCH(bool, valid);
        QFETCH(int, done);
        QFETCH(int, total);
        const std::optional<ConversionProcess::Progress> progress = ConversionProcess::parseProgress(line);
        QCOMPARE(progress.has_value(), valid);
        if (!valid)
            return;
        QCOMPARE(progress->done, done);
        QCOMPARE(progress->total, total);
    }

    // A entrada fecha ao abrir: um programa que lê a entrada até o fim (como o PowerShell com a
    // entrada redirecionada) termina na hora, em vez de ficar preso até o tempo-limite.
    void closedInputLetsTheProgramFinish()
    {
        if (!hasShell())
            QSKIP("Sem /bin/sh neste sistema.");
        QElapsedTimer clock;
        clock.start();
        const Run run = runShell(QStringLiteral("cat > /dev/null"), std::chrono::seconds(5));
        QVERIFY2(run.result.converted, qPrintable(run.result.error));
        QVERIFY(clock.elapsed() < 4000);
    }

    void progressLinesReachTheJob()
    {
        if (!hasShell())
            QSKIP("Sem /bin/sh neste sistema.");
        const Run run
            = runShell(QStringLiteral("echo abrindo; echo 'progress 1 2'; echo 'progress 2 2'"), std::chrono::seconds(5));
        QVERIFY2(run.result.converted, qPrintable(run.result.error));
        QCOMPARE(run.done, (QList<int> {1, 2}));
        QCOMPARE(run.total, 2);
    }

    // Apresentação longa que avisa slide a slide passa do tempo-limite no total e não é cortada.
    void timeoutCountsFromTheLastProgress()
    {
        if (!hasShell())
            QSKIP("Sem /bin/sh neste sistema.");
        const Run run = runShell(
            QStringLiteral("for i in 1 2 3 4 5 6 7 8; do sleep 0.25; echo \"progress $i 8\"; done"),
            std::chrono::milliseconds(1000));
        QVERIFY2(run.result.converted, qPrintable(run.result.error));
        QCOMPARE(run.done.size(), 8);
    }

    void silentProgramStopsAtTheTimeout()
    {
        if (!hasShell())
            QSKIP("Sem /bin/sh neste sistema.");
        const Run run = runShell(QStringLiteral("sleep 5"), std::chrono::milliseconds(300));
        QVERIFY(!run.result.converted);
        QCOMPARE(run.result.error, ConversionProcess::tr("passou do tempo-limite"));
    }

    void cancelStopsTheProgram()
    {
        if (!hasShell())
            QSKIP("Sem /bin/sh neste sistema.");
        QElapsedTimer clock;
        clock.start();
        const Run run = runShell(QStringLiteral("sleep 5"), std::chrono::seconds(10), AlreadyCanceled);
        QVERIFY(!run.result.converted);
        QCOMPARE(run.result.error, ConversionProcess::tr("cancelada"));
        QVERIFY(clock.elapsed() < 4000);
    }
};

QTEST_MAIN(TestConversionProcess)
#include "tst_conversionprocess.moc"
