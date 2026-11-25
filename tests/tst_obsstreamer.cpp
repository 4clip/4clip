#include "ObsEngine.h"

#include <QImage>
#include <QProcess>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace fourclip;

// Transmissão com a libobs de verdade para um servidor RTMP local (o ffmpeg com -listen, no
// 127.0.0.1: nada sai da máquina). Sem ffmpeg, ou sem a libobs iniciando, o teste é pulado.
class TestObsStreamer : public QObject
{
    Q_OBJECT

private:
    static constexpr InputId PictureInput = 1;
    static constexpr int StartMs = 20000;
    static constexpr int StopMs = 10000;
    static constexpr int OnAirMs = 2000;
    static constexpr int ListenMs = 1500;

    QTemporaryDir dir;
    QString ffmpeg;
    std::unique_ptr<ObsEngine> engine;

    Project projectWithPicture() const
    {
        QImage picture(64, 36, QImage::Format_RGB32);
        picture.fill(QColor(30, 90, 200));
        const QString png = dir.filePath(QStringLiteral("cor.png"));
        picture.save(png);
        Input image;
        image.id = PictureInput;
        image.name = QStringLiteral("Imagem");
        image.kind = InputKind::Image;
        image.settings.insert(QStringLiteral("file"), png);
        Project project;
        project.inputs = {image};
        project.program = PictureInput;
        return project;
    }

    static quint16 freePort()
    {
        QTcpServer probe;
        probe.listen(QHostAddress::LocalHost);
        return probe.serverPort();
    }

    // O ffmpeg esperando um emissor RTMP em `port` e jogando o que chega fora.
    std::unique_ptr<QProcess> startReceiver(quint16 port) const
    {
        auto receiver = std::make_unique<QProcess>();
        const QString url = QStringLiteral("rtmp://127.0.0.1:%1/live/teste").arg(port);
        receiver->start(ffmpeg, {QStringLiteral("-hide_banner"), QStringLiteral("-loglevel"), QStringLiteral("error"),
                                 QStringLiteral("-listen"), QStringLiteral("1"), QStringLiteral("-i"), url,
                                 QStringLiteral("-f"), QStringLiteral("null"), QStringLiteral("-")});
        receiver->waitForStarted();
        return receiver;
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        ffmpeg = QStandardPaths::findExecutable(QStringLiteral("ffmpeg"));
        if (ffmpeg.isEmpty())
            ffmpeg = QStandardPaths::findExecutable(QStringLiteral("ffmpeg"), {QStringLiteral("/opt/homebrew/bin"),
                                                                              QStringLiteral("/usr/local/bin")});
        if (ffmpeg.isEmpty())
            QSKIP("ffmpeg não encontrado: sem servidor RTMP local para testar");
        QString error;
        engine = ObsEngine::create(&error);
        if (!engine)
            QSKIP(qPrintable(QStringLiteral("libobs não iniciou: %1").arg(error)));
        engine->loadProject(projectWithPicture());
    }

    void cleanupTestCase() { engine.reset(); }

    // Parar uma transmissão que estava no ar avisa que ela parou. A libobs manda o sinal "stop"
    // antes de a saída deixar de estar ativa: o estado não pode ser lido dela nessa hora.
    void stoppingReportsNotStreaming()
    {
        const quint16 port = freePort();
        const std::unique_ptr<QProcess> receiver = startReceiver(port);
        // O ffmpeg aceita uma conexão só: em vez de sondar a porta, dá tempo de ele abrir.
        QTest::qWait(ListenMs);

        StreamTarget target;
        target.name = QStringLiteral("Local");
        target.server = QStringLiteral("rtmp://127.0.0.1:%1/live").arg(port);
        target.key = QStringLiteral("teste");
        target.hardwareEncoder = false;
        target.reconnect = false;
        engine->setStreamTargets({target});
        QSignalSpy state(engine.get(), &Engine::streamingStateChanged);
        engine->setStreaming(true);
        QTRY_VERIFY_WITH_TIMEOUT(!state.isEmpty() && state.last().first().toBool(), StartMs);
        QTest::qWait(OnAirMs);

        engine->setStreaming(false);
        QTRY_VERIFY_WITH_TIMEOUT(!state.last().first().toBool(), StopMs);
        receiver->kill();
        receiver->waitForFinished();

        // Logo depois de parar, transmitir de novo funciona (as sessões anteriores são soltas).
        const quint16 again = freePort();
        const std::unique_ptr<QProcess> second = startReceiver(again);
        QTest::qWait(ListenMs);
        target.server = QStringLiteral("rtmp://127.0.0.1:%1/live").arg(again);
        engine->setStreamTargets({target});
        state.clear();
        engine->setStreaming(true);
        QTRY_VERIFY_WITH_TIMEOUT(!state.isEmpty() && state.last().first().toBool(), StartMs);
        engine->setStreaming(false);
        QTRY_VERIFY_WITH_TIMEOUT(!state.last().first().toBool(), StopMs);
        second->kill();
        second->waitForFinished();
    }
};

QTEST_MAIN(TestObsStreamer)
#include "tst_obsstreamer.moc"
