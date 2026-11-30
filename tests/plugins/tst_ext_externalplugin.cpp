#include "ExtFakeHost.h"
#include "ExternalPlugin.h"
#include "ExternalPluginStatus.h"

#include <QDataStream>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QStandardPaths>
#include <QtTest>

#include <memory>

using fourclip::ExternalPlugin;
using fourclip::ExternalPluginStatus;
using State = fourclip::ExternalPluginStatus::State;

namespace {

constexpr int CounterInput = 5;
constexpr int WaitMs = 15000;
constexpr int NonBlockingMs = 200;
const QString Count = QStringLiteral("io.fourclip.exemplo.contar");
const QString Crash = QStringLiteral("io.fourclip.exemplo.cair");

fourclip::ExternalPluginSpec exemploSpec(const QStringList &actions = {Count, Crash}, const QStringList &permissions = {})
{
    fourclip::ExternalPluginSpec spec;
    spec.manifest.id = QStringLiteral("io.fourclip.exemplo");
    spec.manifest.permissions = permissions;
    spec.manifest.name = QStringLiteral("Exemplo externo");
    spec.manifest.version = QStringLiteral("1.0.0");
    spec.declaredActions = actions;
    spec.declaredInputTypes = {QStringLiteral("contador")};
    spec.executable = QStringLiteral(FOURCLIP_EXEMPLO_EXE);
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

// Corpo de um GET (vazio se falhou), esperando no máximo WaitMs.
QByteArray fetch(const QUrl &url)
{
    QNetworkAccessManager network;
    std::unique_ptr<QNetworkReply> reply(network.get(QNetworkRequest(url)));
    QSignalSpy finished(reply.get(), &QNetworkReply::finished);
    if (!finished.wait(WaitMs) || reply->error() != QNetworkReply::NoError)
        return {};
    return reply->readAll();
}

fourclip::ExternalPluginOptions fastOptions()
{
    fourclip::ExternalPluginOptions options;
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
        QVERIFY(plugin.runAction(Count, fourclip::NoInput));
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
        QVERIFY(!plugin.runAction(Crash, fourclip::NoInput));
        QVERIFY(!plugin.runAction(QStringLiteral("io.fourclip.exemplo.nada"), fourclip::NoInput));
        plugin.deactivate();
    }

    void crashRestartsAndRegistersAgain()
    {
        ExternalPlugin plugin(exemploSpec(), fastOptions());
        plugin.activate(*m_host);
        waitRunning(plugin, *m_host, 1);
        QVERIFY(plugin.runAction(Crash, fourclip::NoInput));
        QTRY_COMPARE_WITH_TIMEOUT(plugin.status()->restarts(), 1, WaitMs);
        QCOMPARE(m_host->statuses.value(CounterInput), QStringLiteral("Plugin reiniciando"));
        waitRunning(plugin, *m_host, 2);
        QVERIFY(plugin.runAction(Count, fourclip::NoInput));
        QTRY_COMPARE_WITH_TIMEOUT(m_host->events.size(), 1, WaitMs);
        plugin.deactivate();
    }

    void fourCrashesInOneMinuteFail()
    {
        ExternalPlugin plugin(exemploSpec(), fastOptions());
        plugin.activate(*m_host);
        for (int crash = 1; crash <= 4; ++crash) {
            waitRunning(plugin, *m_host, crash);
            QVERIFY(plugin.runAction(Crash, fourclip::NoInput));
            QTRY_VERIFY_WITH_TIMEOUT(plugin.status()->state() != State::Running, WaitMs);
        }
        QTRY_COMPARE_WITH_TIMEOUT(plugin.status()->state(), State::Failed, WaitMs);
        QCOMPARE(plugin.status()->restarts(), 3);
        QCOMPARE(plugin.status()->failureReason(),
                 QStringLiteral("O plugin caiu várias vezes seguidas e não será reiniciado."));
        QVERIFY(!plugin.runAction(Count, fourclip::NoInput));

        plugin.deactivate(); // o operador reativa: tudo recomeça
        plugin.activate(*m_host);
        QTRY_COMPARE_WITH_TIMEOUT(plugin.status()->state(), State::Running, WaitMs);
        QCOMPARE(plugin.status()->restarts(), 0);
        plugin.deactivate();
    }

    // O QML do pacote vem da pasta qml/ ao lado do executável (o build copia) e o
    // CounterController chega como réplica viva: propriedade, NOTIFY e método atravessam.
    void packageQmlAndControllerCross()
    {
        ExternalPlugin plugin(exemploSpec(), fastOptions());
        plugin.activate(*m_host);
        waitRunning(plugin, *m_host, 1);
        QTRY_VERIFY_WITH_TIMEOUT(m_host->controller, WaitMs);
        QVERIFY(m_host->settingsPage.toLocalFile().endsWith(QStringLiteral("/qml/ContadorConfig.qml")));
        QVERIFY(m_host->types.first().tabQml.toLocalFile().endsWith(QStringLiteral("/qml/ContadorAba.qml")));
        QCOMPARE(m_host->types.first().nextAction, Count);
        QObject *controller = m_host->controller;
        QCOMPARE(controller->property("count").toInt(), 0);
        QVERIFY(plugin.runAction(Count, fourclip::NoInput));
        QTRY_COMPARE_WITH_TIMEOUT(controller->property("count").toInt(), 1, WaitMs);
        QVERIFY(QMetaObject::invokeMethod(controller, "reset"));
        QTRY_COMPARE_WITH_TIMEOUT(controller->property("count").toInt(), 0, WaitMs);
        QTRY_VERIFY_WITH_TIMEOUT(m_host->states.value(CounterInput).value(QStringLiteral("count")) == 0, WaitMs);
        plugin.deactivate();
    }

    // Com "localServer" e o motor que desenha páginas: o exemplo abre o servidor na porta que o
    // 4clip reservou e o input recebe a página, que responde de verdade.
    void webPageComesFromTheReservedPort()
    {
        m_host->showsWeb = true;
        ExternalPlugin plugin(exemploSpec({Count, Crash}, {QStringLiteral("localServer")}), fastOptions());
        plugin.activate(*m_host);
        waitRunning(plugin, *m_host, 1);
        QTRY_VERIFY_WITH_TIMEOUT(m_host->webPages.contains(CounterInput), WaitMs);
        const fourclip::plugin::WebPage page = m_host->webPages.value(CounterInput);
        QCOMPARE(page.url.host(), QStringLiteral("127.0.0.1"));
        QVERIFY(page.url.port() > 0);
        QVERIFY(page.transparent);
        QVERIFY(fetch(page.url).contains("id=\"n\""));
        QVERIFY(plugin.runAction(Count, fourclip::NoInput));
        QTRY_COMPARE_WITH_TIMEOUT(fetch(page.url.resolved(QUrl(QStringLiteral("count")))), QByteArray("1"), WaitMs);
        plugin.deactivate();
    }

    // Queda com a página no input: a porta do processo morreu, então o input volta ao quadro
    // (página vazia) enquanto o plugin não reinicia e manda a página de novo.
    void crashReturnsTheInputToTheFrame()
    {
        m_host->showsWeb = true;
        fourclip::ExternalPluginOptions options = fastOptions();
        options.restartDelayMs = 60000; // fica em "reiniciando" durante o teste
        ExternalPlugin plugin(exemploSpec({Count, Crash}, {QStringLiteral("localServer")}), options);
        plugin.activate(*m_host);
        waitRunning(plugin, *m_host, 1);
        QTRY_VERIFY_WITH_TIMEOUT(!m_host->webPages.value(CounterInput).url.isEmpty(), WaitMs);
        QVERIFY(plugin.runAction(Crash, fourclip::NoInput));
        // Aguarda a URL ficar vazia (sinal de que o crash foi detectado e o input voltou ao quadro).
        // O estado pode ser Restarting ou já ter voltado a Running se o restart foi muito rápido.
        QTRY_VERIFY_WITH_TIMEOUT(m_host->webPages.value(CounterInput).url.isEmpty(), WaitMs);
        QVERIFY(m_host->webPages.contains(CounterInput));
        plugin.deactivate();
    }

    void noWebPageWithoutLocalServer()
    {
        m_host->showsWeb = true;
        ExternalPlugin plugin(exemploSpec(), fastOptions());
        plugin.activate(*m_host);
        waitRunning(plugin, *m_host, 1);
        QVERIFY(plugin.runAction(Count, fourclip::NoInput));
        QTRY_VERIFY_WITH_TIMEOUT(m_host->frames.contains(CounterInput), WaitMs);
        QVERIFY(m_host->webPages.isEmpty());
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
        QVERIFY(plugin.findChildren<fourclip::PluginSession *>().isEmpty()); // passou para a aplicação
        QTRY_VERIFY_WITH_TIMEOUT(qApp->findChildren<fourclip::PluginSession *>().isEmpty(), WaitMs);
        QCOMPARE(plugin.status()->state(), State::Stopped);
        QCOMPARE(plugin.status()->restarts(), 0);
    }

    // Trocar de versão destrói o plugin logo depois de desligar: a sessão que está saindo
    // continua viva (prazo de saída inteiro) e some sozinha quando o processo termina.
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
        QCOMPARE(qApp->findChildren<fourclip::PluginSession *>().size(), 1);
        QTRY_VERIFY_WITH_TIMEOUT(qApp->findChildren<fourclip::PluginSession *>().isEmpty(), WaitMs);
    }

    // Desinstalar apaga os arquivos logo depois de desligar: o processo termina antes, sem o
    // prazo de saída (no Windows o executável de um processo vivo não pode ser apagado).
    void endingLeavingProcessesWaitsForTheExit()
    {
        ExternalPlugin plugin(exemploSpec(), fastOptions());
        plugin.activate(*m_host);
        waitRunning(plugin, *m_host, 1);
        plugin.deactivate();
        const QList<fourclip::PluginSession *> leaving = qApp->findChildren<fourclip::PluginSession *>();
        QCOMPARE(leaving.size(), 1);
        QSignalSpy ended(leaving.first(), &fourclip::PluginSession::ended);
        plugin.endLeavingProcesses();
        QCOMPARE(ended.count(), 1); // já saiu, sem voltar ao laço de eventos
        QTRY_VERIFY_WITH_TIMEOUT(qApp->findChildren<fourclip::PluginSession *>().isEmpty(), WaitMs);
    }

    // Um executável que nunca conecta (ou nunca chama hello) não fica "Iniciando" para sempre:
    // o prazo derruba, a RestartPolicy tenta de novo e, depois das quedas, para.
    void silentExecutableTimesOut()
    {
#ifdef Q_OS_WIN
        // O cmd.exe sem argumentos espera comandos na entrada e nunca fala com o 4clip.
        const QString script = QStandardPaths::findExecutable(QStringLiteral("cmd"));
        QVERIFY(!script.isEmpty());
#else
        const QString script = m_host->storage.filePath(QStringLiteral("mudo.sh"));
        QFile file(script);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("#!/bin/sh\nexec sleep 30\n");
        file.close();
        QVERIFY(file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
#endif
        fourclip::ExternalPluginSpec spec = exemploSpec();
        spec.executable = script;
        spec.workingDirectory = m_host->storage.path();
        fourclip::ExternalPluginOptions options = fastOptions();
        options.handshakeTimeoutMs = 200;
        ExternalPlugin plugin(spec, options);
        plugin.activate(*m_host);
        QTRY_COMPARE_WITH_TIMEOUT(plugin.status()->state(), State::Failed, WaitMs);
        QCOMPARE(plugin.status()->failure(), ExternalPluginStatus::Failure::TooManyCrashes);
    }

    void missingExecutableFails()
    {
        fourclip::ExternalPluginSpec spec = exemploSpec();
        spec.executable = m_host->storage.filePath(QStringLiteral("nao-existe"));
        ExternalPlugin plugin(spec, fastOptions());
        plugin.activate(*m_host);
        QTRY_COMPARE_WITH_TIMEOUT(plugin.status()->state(), State::Failed, WaitMs);
        QCOMPARE(plugin.status()->failure(), ExternalPluginStatus::Failure::FailedToStart);
    }
};

QTEST_GUILESS_MAIN(TestExternalPlugin)
#include "tst_ext_externalplugin.moc"
