#include "ObsEncoders.h"
#include "ListenerPortProbe.h"
#include "ObsEngine.h"
#include "StreamSource.h"

#include <QElapsedTimer>
#include <QImage>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QUdpSocket>

#include <obs.hpp>

#include <functional>
#include <memory>

using namespace take;

// Input Stream (SRT) com a libobs de verdade, sem rede fora do 127.0.0.1: o próprio program do
// Take (uma imagem vermelha) sai por uma ffmpeg_output em MPEG-TS sobre SRT e volta por um input
// Stream. Cobre o caller (o input chama a saída em modo listener) e o listener (a saída chama o
// input), com senha cheia de caracteres que o FFmpeg leria como separadores: conecta, recebe
// quadros (a miniatura do input fica vermelha), perde o sinal quando a saída para e volta quando
// ela religa. Senha errada nunca conecta. Sem a libobs iniciando nesta máquina, o teste é pulado.
class TestObsStream : public QObject
{
    Q_OBJECT

private:
    static constexpr int ConnectTimeoutMs = 20000;
    static constexpr int LostTimeoutMs = 15000;
    static constexpr int LatencyMs = 120;
    static constexpr InputId ProgramInput = 1;

    QTemporaryDir dir;
    std::unique_ptr<ObsEngine> engine;
    QHash<int, int> signalOf; // último InputSignal avisado por input

    static QString passphrase() { return QStringLiteral("senha do 'Take'=ok\\1"); }

    static int freeUdpPort()
    {
        QUdpSocket socket;
        socket.bind(QHostAddress::LocalHost, 0);
        return socket.localPort();
    }

    // A ffmpeg_output fala direto com o libsrt do FFmpeg: a senha vai no endereço, codificada.
    static QString senderUrl(int port, const QString &mode, const QString &secret)
    {
        // A ffmpeg_mpegts_muxer lê a senha do endereço como está (av_find_info_tag, sem decodificar
        // %XX): vai crua, no fim, e o teste não usa '&' na senha. O input do Take recebe a senha pelas
        // opções do FFmpeg, escapada (é isso que o teste confere).
        Q_ASSERT(!secret.contains(QLatin1Char('&')));
        return QStringLiteral("srt://127.0.0.1:%1?mode=%2&latency=%3&passphrase=%4")
            .arg(port)
            .arg(mode)
            .arg(LatencyMs * 1000)
            .arg(secret);
    }

    // O program do Take em MPEG-TS (codecs padrão do formato) por SRT.
    // Emissor de teste: a ffmpeg_mpegts_muxer (a saída de SRT do OBS), com encoders, endereço pelo
    // serviço como no OBS. Não a ffmpeg_output: ela recebe vídeo cru e, ao parar, a thread de vídeo
    // ainda chamava o callback já desligado (crash); e depois de uma conexão recusada ela travava no
    // obs_output_destroy. A mpegts para a tentativa de conexão quando a saída para.
    struct MpegtsSender
    {
        OBSServiceAutoRelease service;
        OBSEncoderAutoRelease video;
        OBSEncoderAutoRelease audio;
        OBSOutputAutoRelease output;
    };

    static std::unique_ptr<MpegtsSender> startMpegtsSender(const QString &url)
    {
        auto sender = std::make_unique<MpegtsSender>();
        OBSDataAutoRelease serviceSettings = obs_data_create();
        obs_data_set_string(serviceSettings, "server", url.toUtf8().constData());
        obs_data_set_string(serviceSettings, "key", "");
        sender->service = obs_service_create("rtmp_custom", "SRT de teste", serviceSettings, nullptr);
        sender->video = ObsEncoders::createVideo({RecordingTarget::Codec::H264, 1500, 128}, "SRT de teste",
                                                 obs_get_video());
        sender->audio = ObsEncoders::createAudio(128, "SRT de teste");
        sender->output = obs_output_create("ffmpeg_mpegts_muxer", "SRT de teste", nullptr, nullptr);
        if (!sender->service || !sender->video || !sender->audio || !sender->output)
            return nullptr;
        obs_encoder_set_audio(sender->audio, obs_get_audio());
        obs_output_set_video_encoder(sender->output, sender->video);
        obs_output_set_audio_encoder(sender->output, sender->audio, 0);
        obs_output_set_service(sender->output, sender->service);
        if (!obs_output_start(sender->output))
            qWarning() << "ffmpeg_mpegts_muxer não iniciou:" << obs_output_get_last_error(sender->output);
        return sender;
    }

    static void stopMpegtsSender(std::unique_ptr<MpegtsSender> &sender)
    {
        if (!sender)
            return;
        obs_output_stop(sender->output);
        sender.reset();
    }

    static Input streamInput(InputId id, const QString &url, StreamSource::SrtMode mode, const QString &secret,
                             bool reconnect = true)
    {
        StreamSource source;
        source.url = url;
        source.srtMode = mode;
        source.latencyMs = LatencyMs;
        source.reconnect = reconnect;
        Input input;
        input.id = id;
        input.name = QStringLiteral("Stream %1").arg(id);
        input.kind = InputKind::Stream;
        input.settings = source.toSettings();
        input.secret = secret;
        return input;
    }

    QString picture(const QString &name, QColor color) const
    {
        QImage image(320, 180, QImage::Format_RGB32);
        image.fill(color);
        const QString path = dir.filePath(name);
        image.save(path);
        return path;
    }

    bool waitForSignal(int input, InputSignal::Value wanted, int timeoutMs)
    {
        QElapsedTimer clock;
        clock.start();
        while (signalOf.value(input, -1) != wanted && clock.elapsed() < timeoutMs)
            QTest::qWait(100);
        return signalOf.value(input, -1) == wanted;
    }

    static bool waitForPortFree(int port, int timeoutMs)
    {
        QElapsedTimer clock;
        clock.start();
        while (clock.elapsed() < timeoutMs) {
            QUdpSocket probe;
            if (probe.bind(QHostAddress::LocalHost, quint16(port)))
                return true;
            QTest::qWait(200);
        }
        return false;
    }

    static bool isRed(QColor color) { return color.red() > 150 && color.green() < 90 && color.blue() < 90; }

    // A imagem que chegou pelo stream (a do program: vermelha) na miniatura do input.
    bool waitForRedThumbnail(int input)
    {
        bool found = false;
        const auto connection = connect(engine.get(), &Engine::thumbnailReady, this, [&](int key, const QImage &image) {
            if (key == input && !image.isNull())
                found = found || isRed(image.pixelColor(image.width() / 2, image.height() / 2));
        });
        QElapsedTimer clock;
        clock.start();
        while (!found && clock.elapsed() < ConnectTimeoutMs)
            QTest::qWait(100);
        disconnect(connection);
        return found;
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(dir.isValid());
        QString error;
        engine = ObsEngine::create(&error);
        if (!engine)
            QSKIP(qPrintable(QStringLiteral("libobs não iniciou: %1").arg(error)));
        connect(engine.get(), &Engine::inputSignalChanged, this,
                [this](int input, int signal) { signalOf.insert(input, signal); });

        Input red;
        red.id = ProgramInput;
        red.name = QStringLiteral("Vermelho");
        red.kind = InputKind::Image;
        red.settings = {{QStringLiteral("file"), picture(QStringLiteral("vermelho.png"), QColor(220, 30, 30))},
                        {QStringLiteral("fit"), QStringLiteral("fill")}};
        Project project;
        project.name = QStringLiteral("Teste");
        project.inputs = {red};
        project.program = ProgramInput;
        engine->loadProject(project);
        engine->setProgramSource(ProgramInput);
    }

    void cleanupTestCase() { engine.reset(); }

    void callerConnectsLosesAndComesBack()
    {
        const int port = freeUdpPort();
        const QString listen = senderUrl(port, QStringLiteral("listener"), passphrase());
        auto sender = startMpegtsSender(listen);
        QVERIFY(sender);

        constexpr InputId Caller = 2;
        engine->addInput(streamInput(Caller, QStringLiteral("srt://127.0.0.1:%1").arg(port),
                                     StreamSource::SrtMode::Caller, passphrase()));
        engine->setThumbnailKeys({Caller});
        QVERIFY(waitForSignal(Caller, InputSignal::Live, ConnectTimeoutMs));
        QVERIFY(waitForRedThumbnail(Caller));

        stopMpegtsSender(sender);
        QVERIFY(waitForSignal(Caller, InputSignal::Lost, LostTimeoutMs));

        sender = startMpegtsSender(listen); // a saída volta: o input reconecta sozinho (a cada 2 s)
        QVERIFY(waitForSignal(Caller, InputSignal::Live, ConnectTimeoutMs));
        stopMpegtsSender(sender);
        engine->removeInput(Caller);
    }

    void listenerReceivesFromACaller()
    {
        const int port = freeUdpPort();
        constexpr InputId Listener = 3;
        engine->addInput(streamInput(Listener, QStringLiteral("srt://127.0.0.1:%1").arg(port),
                                     StreamSource::SrtMode::Listener, passphrase()));
        QTest::qWait(500);
        QCOMPARE(signalOf.value(Listener, -1), int(InputSignal::Connecting)); // esperando quem envia

        auto sender = startMpegtsSender(senderUrl(port, QStringLiteral("caller"), passphrase()));
        QVERIFY(sender);
        QVERIFY(waitForSignal(Listener, InputSignal::Live, ConnectTimeoutMs));
        stopMpegtsSender(sender);
        QVERIFY(waitForSignal(Listener, InputSignal::Lost, LostTimeoutMs));
        engine->removeInput(Listener);
    }

    // "Reconectar sozinho" desligado num listener: "Reconectar" refaz a fonte na mesma porta (a
    // antiga precisa soltá-la antes) e volta a receber; depois de cair, a fonte para de tentar e
    // quem chama de novo não entra até o próximo "Reconectar".
    void manualListenerComesBackOnlyWithReconnect()
    {
        const int port = freeUdpPort();
        constexpr InputId Manual = 5;
        const Input input = streamInput(Manual, QStringLiteral("srt://127.0.0.1:%1").arg(port),
                                        StreamSource::SrtMode::Listener, passphrase(), false);
        engine->addInput(input);
        QTest::qWait(500);
        engine->updateInput(input); // "Reconectar" com a porta aberta pela fonte anterior
        QTest::qWait(500);

        auto sender = startMpegtsSender(senderUrl(port, QStringLiteral("caller"), passphrase()));
        QVERIFY(waitForSignal(Manual, InputSignal::Live, ConnectTimeoutMs));
        stopMpegtsSender(sender);
        QVERIFY(waitForSignal(Manual, InputSignal::Lost, LostTimeoutMs));

        // Parada de verdade: a fonte soltou a porta (dá para escutar nela de novo). Não se testa com
        // um caller aqui: sem ninguém escutando, a ffmpeg_output de teste trava ao parar.
        QVERIFY(waitForPortFree(port, 6000));
        QVERIFY(signalOf.value(Manual, -1) != InputSignal::Live);

        engine->updateInput(input); // "Reconectar"
        sender = startMpegtsSender(senderUrl(port, QStringLiteral("caller"), passphrase()));
        QVERIFY(waitForSignal(Manual, InputSignal::Live, ConnectTimeoutMs));
        stopMpegtsSender(sender);
        engine->removeInput(Manual);
    }

    // Outro programa com a porta: o input não fica "conectando" para sempre. Vira PortInUse e,
    // quando a porta solta, liga sozinho e recebe quem chama.
    void busyPortIsReportedAndRecovers()
    {
        auto other = std::make_unique<QUdpSocket>();
        QVERIFY(other->bind(QHostAddress::AnyIPv4, 0, QAbstractSocket::DontShareAddress));
        const int port = other->localPort();
        constexpr InputId Busy = 6;
        engine->addInput(streamInput(Busy, QStringLiteral("srt://127.0.0.1:%1").arg(port),
                                     StreamSource::SrtMode::Listener, passphrase()));
        QVERIFY(waitForSignal(Busy, InputSignal::PortInUse, ListenerPortProbe::RetryMs * 3));

        other.reset(); // o outro programa fechou
        QVERIFY(waitForSignal(Busy, InputSignal::Connecting, ListenerPortProbe::RetryMs * 3));
        auto sender = startMpegtsSender(senderUrl(port, QStringLiteral("caller"), passphrase()));
        QVERIFY(sender);
        QVERIFY(waitForSignal(Busy, InputSignal::Live, ConnectTimeoutMs));
        stopMpegtsSender(sender);
        QVERIFY(waitForSignal(Busy, InputSignal::Lost, LostTimeoutMs));
        engine->removeInput(Busy);
    }

    // "Reconectar" com a porta ainda presa pela fonte anterior do próprio input não é outro
    // programa: nunca vira PortInUse.
    void ownPortIsNotReportedAsBusy()
    {
        const int port = freeUdpPort();
        constexpr InputId Own = 7;
        const Input input = streamInput(Own, QStringLiteral("srt://127.0.0.1:%1").arg(port),
                                        StreamSource::SrtMode::Listener, passphrase());
        QList<int> seen;
        const auto connection = connect(engine.get(), &Engine::inputSignalChanged, this,
                                        [&seen](int id, int value) { if (id == Own) seen.append(value); });
        engine->addInput(input);
        QTest::qWait(500);
        engine->updateInput(input);
        engine->updateInput(input);
        QTest::qWait(ListenerPortProbe::RetryMs * 2);
        disconnect(connection);
        QVERIFY2(!seen.contains(int(InputSignal::PortInUse)), qPrintable(QString::number(seen.size())));
        QCOMPARE(signalOf.value(Own, -1), int(InputSignal::Connecting));
        engine->removeInput(Own);
    }

    // O input escuta com outra senha; quem chama com a certa é recusado e nada chega. (Nesta
    // ordem a saída de teste desiste sozinha; esperando como listener, ela travaria ao parar.)
    void wrongPassphraseNeverConnects()
    {
        const int port = freeUdpPort();
        constexpr InputId Wrong = 4;
        engine->addInput(streamInput(Wrong, QStringLiteral("srt://127.0.0.1:%1").arg(port),
                                     StreamSource::SrtMode::Listener, QStringLiteral("outra senha qualquer")));
        QTest::qWait(500);
        auto sender = startMpegtsSender(senderUrl(port, QStringLiteral("caller"), passphrase()));
        QVERIFY(sender);
        QVERIFY(!waitForSignal(Wrong, InputSignal::Live, 6000));
        QCOMPARE(signalOf.value(Wrong, -1), int(InputSignal::Connecting));
        stopMpegtsSender(sender);
        engine->removeInput(Wrong);
    }
};

QTEST_MAIN(TestObsStream)
#include "tst_obsstream.moc"
