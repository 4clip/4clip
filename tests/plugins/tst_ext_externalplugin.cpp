#include "ExtFakeHost.h"
#include "ExternalPlugin.h"
#include "ExternalPluginStatus.h"

#include <QDataStream>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QtTest>

#include <memory>

using take::ExternalPlugin;
using take::ExternalPluginStatus;
using State = take::ExternalPluginStatus::State;

namespace {

constexpr int CounterInput = 5;
constexpr int WaitMs = 15000;
constexpr int NonBlockingMs = 200;
const QString Count = QStringLiteral("app.take.exemplo.contar");
const QString Crash = QStringLiteral("app.take.exemplo.cair");

take::ExternalPluginSpec exemploSpec(const QStringList &actions = {Count, Crash})
{
    take::ExternalPluginSpec spec;
    spec.manifest.id = QStringLiteral("app.take.exemplo");
    spec.manifest.name = QStringLiteral("Exemplo externo");
    spec.manifest.version = QStringLiteral("1.0.0");
    spec.declaredActions = actions;
    spec.declaredInputTypes = {QStringLiteral("contador")};
    spec.executable = QStringLiteral(TAKE_EXEMPLO_EXE);
    spec.workingDirectory = QFileInfo(spec.executable).absolutePath();
    return spec;
}

// Largura e altura do cabeçalho IHDR de um PNG (sem depender do QtGui).
QSize pngSize(const QString &path)
{
    constexpr int SizeOffset = 16;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || !file.read(8).startsWith("\x89PNG"))
        return {};
    file.seek(SizeOffset);
    QDataStream stream(&file);
    quint32 width = 0;
    quint32 height = 0;
    stream >> width >> height;
    return QSize(int(width), int(height));
}

take::ExternalPluginOptions fastOptions()
{
    take::ExternalPluginOptions options;
    options.restartDelayMs = 10;
    options.clock = [] { return qint64(0); }; // todas as quedas no mesmo minuto
    return options;
}

} // namespace

class TestExternalPlugin : public QObject
{
    Q_OBJECT

private:
    ExtFakeHost *m_host = nullptr;

    static void waitRunning(ExternalPlugin &plugin, ExtFakeHost &host, int registrations)
    {
        QTRY_COMPARE_WITH_TIMEOUT(plugin.status()->state(), State::Running, WaitMs);
        QTRY_COMPARE_WITH_TIMEOUT(host.actionCount(Count), registrations, WaitMs);
    }

private slots:
    void init()
    {
        m_host = new ExtFakeHost;
        m_host->ownInputs.append({CounterInput, QStringLiteral("Contador"), QStringLiteral("contador"), {}});
    }

    void cleanup()
    {
        delete m_host;
        m_host = nullptr;
    }

    void startsAndRegisters()
    {
        ExternalPlugin plugin(exemploSpec(), fastOptions());
        QElapsedTimer timer;
        timer.start();
        plugin.activate(*m_host);
        QVERIFY(timer.elapsed() < NonBlockingMs);
        QCOMPARE(plugin.status()->state(), State::Starting);
        waitRunning(plugin, *m_host, 1);
        QTRY_COMPARE_WITH_TIMEOUT(m_host->actionCount(Crash), 1, WaitMs);
        QCOMPARE(m_host->types.size(), 1);
        QCOMPARE(m_host->types.first().typeId, QStringLiteral("contador"));
        plugin.deactivate();
    }

    void actionPublishesEventAndDrawsFrame()
    {
        ExternalPlugin plugin(exemploSpec(), fastOptions());
        plugin.activate(*m_host);
        waitRunning(plugin, *m_host, 1);
        QElapsedTimer timer;
        timer.start();
        QVERIFY(plugin.runAction(Count, take::NoInput));
        QVERIFY(timer.elapsed() < NonBlockingMs);
        QTRY_COMPARE_WITH_TIMEOUT(m_host->events.size(), 1, WaitMs);
        QCOMPARE(m_host->events.first().first, QStringLiteral("exemplo.contou"));
        QCOMPARE(m_host->events.first().second.value(QStringLiteral("count")).toInt(), 1);
        QTRY_VERIFY_WITH_TIMEOUT(m_host->frames.contains(CounterInput), WaitMs);
        const QFileInfo frame(m_host->frames.value(CounterInput));
        QVERIFY(frame.isFile());
        QCOMPARE(pngSize(frame.filePath()), QSize(1280, 720));
        QTRY_VERIFY_WITH_TIMEOUT(m_host->states.value(CounterInput).value(QStringLiteral("count")) == 1, WaitMs);
        plugin.deactivate();
    }

    void undeclaredActionStaysOut()
    {
        ExternalPlugin plugin(exemploSpec({Count}), fastOptions());
        plugin.activate(*m_host);
        waitRunning(plugin, *m_host, 1);
        QCOMPARE(m_host->actionCount(Crash), 0);
        QVERIFY(!plugin.runAction(Crash, take::NoInput));
        QVERIFY(!plugin.runAction(QStringLiteral("app.take.exemplo.nada"), take::NoInput));
        plugin.deactivate();
    }

    void crashRestartsAndRegistersAgain()
    {
        ExternalPlugin plugin(exemploSpec(), fastOptions());
        plugin.activate(*m_host);
        waitRunning(plugin, *m_host, 1);
        QVERIFY(plugin.runAction(Crash, take::NoInput));
        QTRY_COMPARE_WITH_TIMEOUT(plugin.status()->restarts(), 1, WaitMs);
        QCOMPARE(m_host->statuses.value(CounterInput), QStringLiteral("Plugin reiniciando"));
        waitRunning(plugin, *m_host, 2);
        QVERIFY(plugin.runAction(Count, take::NoInput));
        QTRY_COMPARE_WITH_TIMEOUT(m_host->events.size(), 1, WaitMs);
        plugin.deactivate();
    }

    void fourCrashesInOneMinuteFail()
    {
        ExternalPlugin plugin(exemploSpec(), fastOptions());
        plugin.activate(*m_host);
        for (int crash = 1; crash <= 4; ++crash) {
            waitRunning(plugin, *m_host, crash);
            QVERIFY(plugin.runAction(Crash, take::NoInput));
            QTRY_VERIFY_WITH_TIMEOUT(plugin.status()->state() != State::Running, WaitMs);
        }
        QTRY_COMPARE_WITH_TIMEOUT(plugin.status()->state(), State::Failed, WaitMs);
        QCOMPARE(plugin.status()->restarts(), 3);
        QCOMPARE(plugin.status()->failureReason(),
                 QStringLiteral("O plugin caiu várias vezes seguidas e não será reiniciado."));
        QVERIFY(!plugin.runAction(Count, take::NoInput));

        plugin.deactivate(); // o operador reativa: tudo recomeça
        plugin.activate(*m_host);
        QTRY_COMPARE_WITH_TIMEOUT(plugin.status()->state(), State::Running, WaitMs);
        QCOMPARE(plugin.status()->restarts(), 0);
        plugin.deactivate();
    }

    void deactivateEndsProcessWithoutBlocking()
    {
        ExternalPlugin plugin(exemploSpec(), fastOptions());
        plugin.activate(*m_host);
        waitRunning(plugin, *m_host, 1);
        QElapsedTimer timer;
        timer.start();
        plugin.deactivate();
        QVERIFY(timer.elapsed() < NonBlockingMs);
        QCOMPARE(plugin.status()->state(), State::Stopped);
        QVERIFY(plugin.findChildren<take::PluginSession *>().isEmpty()); // passou para a aplicação
        QTRY_VERIFY_WITH_TIMEOUT(qApp->findChildren<take::PluginSession *>().isEmpty(), WaitMs);
        QCOMPARE(plugin.status()->state(), State::Stopped);
        QCOMPARE(plugin.status()->restarts(), 0);
    }

    // Trocar de versão ou desinstalar destrói o plugin logo depois de desligar: a sessão que está
    // saindo continua viva (prazo de saída inteiro) e some sozinha quando o processo termina.
    void destroyingAfterDeactivateKeepsTheExitGrace()
    {
        auto plugin = std::make_unique<ExternalPlugin>(exemploSpec(), fastOptions());
        plugin->activate(*m_host);
        waitRunning(*plugin, *m_host, 1);
        plugin->deactivate();
        QElapsedTimer timer;
        timer.start();
        plugin.reset();
        QVERIFY(timer.elapsed() < NonBlockingMs);
        QCOMPARE(qApp->findChildren<take::PluginSession *>().size(), 1);
        QTRY_VERIFY_WITH_TIMEOUT(qApp->findChildren<take::PluginSession *>().isEmpty(), WaitMs);
    }

    // Um executável que nunca conecta (ou nunca chama hello) não fica "Iniciando" para sempre:
    // o prazo derruba, a RestartPolicy tenta de novo e, depois das quedas, para.
    void silentExecutableTimesOut()
    {
        const QString script = m_host->storage.filePath(QStringLiteral("mudo.sh"));
        QFile file(script);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("#!/bin/sh\nexec sleep 30\n");
        file.close();
        QVERIFY(file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        take::ExternalPluginSpec spec = exemploSpec();
        spec.executable = script;
        spec.workingDirectory = m_host->storage.path();
        take::ExternalPluginOptions options = fastOptions();
        options.handshakeTimeoutMs = 200;
        ExternalPlugin plugin(spec, options);
        plugin.activate(*m_host);
        QTRY_COMPARE_WITH_TIMEOUT(plugin.status()->state(), State::Failed, WaitMs);
        QCOMPARE(plugin.status()->failure(), ExternalPluginStatus::Failure::TooManyCrashes);
    }

    void missingExecutableFails()
    {
        take::ExternalPluginSpec spec = exemploSpec();
        spec.executable = m_host->storage.filePath(QStringLiteral("nao-existe"));
        ExternalPlugin plugin(spec, fastOptions());
        plugin.activate(*m_host);
        QTRY_COMPARE_WITH_TIMEOUT(plugin.status()->state(), State::Failed, WaitMs);
        QCOMPARE(plugin.status()->failure(), ExternalPluginStatus::Failure::FailedToStart);
    }
};

QTEST_GUILESS_MAIN(TestExternalPlugin)
#include "tst_ext_externalplugin.moc"
