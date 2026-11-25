#include "DraftPreview.h"
#include "InputCatalog.h"
#include "InputDraft.h"
#include "ProjectSerializer.h"
#include "SignalTracker.h"
#include "SrtAddress.h"
#include "StreamPlayback.h"
#include "StreamSource.h"
#include "StreamUrl.h"

#include <QTest>
#include <QUrlQuery>

using namespace fourclip;

// Input Stream no domínio: endereços aceitos e recusados, o que o motor recebe (URL do SRT,
// senha nas opções do FFmpeg), o rascunho, o preset (a senha nunca vai) e o SignalTracker.
class TestStreamInput : public QObject
{
    Q_OBJECT

private:
    static StreamSource source(const QString &url, StreamSource::SrtMode mode = StreamSource::SrtMode::Listener)
    {
        StreamSource result;
        result.url = url;
        result.srtMode = mode;
        return result;
    }

    static Input streamInput(const StreamSource &stream, const QString &secret = {})
    {
        Input input;
        input.id = 7;
        input.name = QStringLiteral("Congregação Centro");
        input.kind = InputKind::Stream;
        input.settings = stream.toSettings();
        input.secret = secret;
        return input;
    }

    static const QString Passphrase() { return QStringLiteral("senha muito'secreta=1"); }

private slots:
    // O NDI também está no catálogo; quem diz se ele dá para usar é o motor (InputsController).
    void streamAndNdiAreDifferentKindsInTheCatalog()
    {
        QVERIFY(InputCatalog::isAvailable(InputKind::Stream));
        QVERIFY(InputCatalog::isAvailable(InputKind::Network));
        QVERIFY(InputKind::hasAudio(InputKind::Stream));
        QVERIFY(InputKind::displayName(InputKind::Network) != InputKind::displayName(InputKind::Stream));
    }

    void acceptedUrls_data()
    {
        QTest::addColumn<QString>("url");
        QTest::addColumn<int>("mode");
        QTest::addColumn<QString>("protocol");
        QTest::newRow("srt listener") << "srt://0.0.0.0:9000" << int(StreamSource::SrtMode::Listener) << "SRT";
        QTest::newRow("srt listener sem host") << "srt://:9000" << int(StreamSource::SrtMode::Listener) << "SRT";
        QTest::newRow("srt caller") << "srt://192.168.0.20:9000?streamid=sala" << int(StreamSource::SrtMode::Caller)
                                    << "SRT";
        QTest::newRow("rtmp") << "rtmp://servidor.igreja/live/chave" << 0 << "RTMP";
        QTest::newRow("rtmps") << "rtmps://servidor.igreja:443/live/chave" << 0 << "RTMPS";
        QTest::newRow("hls") << "https://cdn.exemplo.com/igreja/index.m3u8" << 0 << "HLS";
        QTest::newRow("rtsp") << "rtsp://192.168.0.30:554/stream1" << 0 << "RTSP";
        QTest::newRow("rist") << "rist://@:5000" << 0 << "RIST";
        QTest::newRow("udp") << "udp://@:1234" << 0 << "UDP";
    }

    void acceptedUrls()
    {
        QFETCH(QString, url);
        QFETCH(int, mode);
        QFETCH(QString, protocol);
        QCOMPARE(StreamUrl::problem(source(url, StreamSource::SrtMode(mode)), {}), QString());
        QCOMPARE(StreamUrl::protocolName(url), protocol);
    }

    void refusedUrls_data()
    {
        QTest::addColumn<QString>("url");
        QTest::addColumn<int>("mode");
        QTest::addColumn<QString>("passphrase");
        QTest::addColumn<QString>("mentions");
        QTest::newRow("vazio") << "" << 0 << "" << "Cole";
        QTest::newRow("sem esquema") << "192.168.0.20:9000" << 0 << "" << "não reconhecido";
        QTest::newRow("esquema desconhecido") << "ftp://servidor/arquivo" << 0 << "" << "não reconhecido";
        QTest::newRow("srt sem porta") << "srt://192.168.0.20" << int(StreamSource::SrtMode::Caller) << ""
                                       << "porta";
        QTest::newRow("caller sem servidor") << "srt://0.0.0.0:9000" << int(StreamSource::SrtMode::Caller) << ""
                                             << "caller";
        QTest::newRow("senha no endereço") << "srt://:9000?passphrase=abcdefghijk" << int(StreamSource::SrtMode::Listener) << "" << "Senha";
        QTest::newRow("senha curta") << "srt://:9000" << int(StreamSource::SrtMode::Listener) << "curta" << "10 a 79";
        QTest::newRow("senha longa") << "srt://:9000" << int(StreamSource::SrtMode::Listener) << QString(80, QLatin1Char('a')) << "10 a 79";
        QTest::newRow("senha com quebra") << "srt://:9000" << int(StreamSource::SrtMode::Listener) << "linha um\nlinha dois" << "quebra";
        QTest::newRow("rtmp sem servidor") << "rtmp:///live/chave" << 0 << "" << "servidor";
    }

    void refusedUrls()
    {
        QFETCH(QString, url);
        QFETCH(int, mode);
        QFETCH(QString, passphrase);
        QFETCH(QString, mentions);
        const QString problem = StreamUrl::problem(source(url, StreamSource::SrtMode(mode)), passphrase);
        QVERIFY2(problem.contains(mentions), qPrintable(problem));
    }

    void latencyOutsideTheLimitsIsRefused()
    {
        StreamSource stream = source(QStringLiteral("srt://:9000"));
        stream.latencyMs = 5;
        QVERIFY(StreamUrl::problem(stream, {}).contains(QStringLiteral("latência")));
    }

    void srtUrlCarriesModeAndLatencyInMicroseconds()
    {
        StreamSource stream = source(QStringLiteral("srt://192.168.0.20:9000?streamid=sala&latency=1&mode=listener"),
                                     StreamSource::SrtMode::Caller);
        stream.latencyMs = 250;
        const QUrl url(StreamPlayback::srtUrl(stream));
        const QUrlQuery query(url);
        QCOMPARE(url.host(), QStringLiteral("192.168.0.20"));
        QCOMPARE(url.port(), 9000);
        QCOMPARE(query.allQueryItemValues(QStringLiteral("mode")), QStringList{QStringLiteral("caller")});
        QCOMPARE(query.allQueryItemValues(QStringLiteral("latency")), QStringList{QStringLiteral("250000")});
        QCOMPARE(query.queryItemValue(QStringLiteral("streamid")), QStringLiteral("sala"));
    }

    void listenerWithoutHostListensEverywhere()
    {
        const QUrl url(StreamPlayback::srtUrl(source(QStringLiteral("srt://:9000"))));
        QCOMPARE(url.host(), QStringLiteral("0.0.0.0"));
        QCOMPARE(QUrlQuery(url).queryItemValue(QStringLiteral("mode")), QStringLiteral("listener"));
    }

    void listenerOnOneInterfaceKeepsItsAddress()
    {
        QCOMPARE(StreamPlayback::srtUrl(source(QStringLiteral("srt://192.168.0.10:9000"))),
                 QStringLiteral("srt://192.168.0.10:9000?mode=listener&latency=200000"));
    }

    void passphraseGoesToOptionsNeverToTheUrl()
    {
        const StreamPlayback withSecret = StreamPlayback::from(streamInput(source(QStringLiteral("srt://:9000")), Passphrase()));
        QVERIFY(!withSecret.url.contains(QStringLiteral("secreta")));
        QVERIFY(!withSecret.url.contains(QStringLiteral("passphrase")));
        QCOMPARE(withSecret.ffmpegOptions, QStringLiteral("passphrase=senha\\ muito\\'secreta\\=1"));
        QCOMPARE(withSecret.inputFormat, QStringLiteral("mpegts"));

        const StreamPlayback withoutSecret = StreamPlayback::from(streamInput(source(QStringLiteral("srt://:9000"))));
        QVERIFY(withoutSecret.ffmpegOptions.isEmpty());
    }

    void otherProtocolsPassAsTheyAre()
    {
        const QString url = QStringLiteral("https://cdn.exemplo.com/igreja/index.m3u8");
        StreamSource stream = source(url);
        stream.buffering = StreamSource::Buffering::LowLatency;
        stream.reconnect = false;
        const StreamPlayback playback = StreamPlayback::from(streamInput(stream, Passphrase()));
        QCOMPARE(playback.url, url);
        QVERIFY(playback.inputFormat.isEmpty());
        // Senha só vale no SRT; HTTP/HLS ganha o tempo limite de leitura.
        QCOMPARE(playback.ffmpegOptions, QStringLiteral("rw_timeout=10000000"));
        QCOMPARE(playback.bufferingMb, StreamPlayback::LowLatencyBufferMb);
        // Sem "reconectar sozinho": continua tentando até conectar e só para depois de cair.
        QCOMPARE(playback.reconnectDelaySec, StreamSource::DefaultRetrySec);
        QVERIFY(playback.stopsWhenLost);
    }

    void tcpProtocolsGetAReadTimeout_data()
    {
        QTest::addColumn<QString>("url");
        QTest::addColumn<QString>("options");
        QTest::newRow("rtmp") << "rtmp://servidor/live/chave" << "rw_timeout=10000000";
        QTest::newRow("rtmps") << "rtmps://servidor:443/live/chave" << "rw_timeout=10000000";
        QTest::newRow("hls") << "https://cdn.exemplo.com/igreja/index.m3u8" << "rw_timeout=10000000";
        QTest::newRow("rtsp") << "rtsp://192.168.0.30:554/stream1" << "timeout=10000000";
        QTest::newRow("srt") << "srt://:9000" << "";
        QTest::newRow("udp") << "udp://@:1234" << "";
    }

    void tcpProtocolsGetAReadTimeout()
    {
        QFETCH(QString, url);
        QFETCH(QString, options);
        QCOMPARE(StreamPlayback::from(streamInput(source(url))).ffmpegOptions, options);
    }

    void reconnectingKeepsTheChosenInterval()
    {
        StreamSource stream = source(QStringLiteral("srt://:9000"));
        stream.retrySec = 10;
        const StreamPlayback playback = StreamPlayback::from(streamInput(stream));
        QCOMPARE(playback.reconnectDelaySec, 10);
        QVERIFY(!playback.stopsWhenLost);
        QVariantMap settings = stream.toSettings();
        settings.insert(QStringLiteral("retrySec"), 7); // fora das opções: volta ao padrão
        QCOMPARE(StreamSource::fromSettings(settings).retrySec, StreamSource::DefaultRetrySec);
    }

    void passphraseLimitIsInUtf8Bytes()
    {
        const StreamSource stream = source(QStringLiteral("srt://:9000"));
        const QString accented(45, QChar(0x00E7)); // 45 "ç" = 90 bytes
        QVERIFY(StreamUrl::problem(stream, accented).contains(QStringLiteral("10 a 79")));
        QCOMPARE(StreamUrl::problem(stream, QString(39, QChar(0x00E7))), QString()); // 78 bytes
        QCOMPARE(StreamUrl::problem(stream, QString(5, QChar(0x00E7))), QString()); // 10 bytes
        QVERIFY(!StreamUrl::problem(stream, QString(4, QChar(0x00E7))).isEmpty()); // 8 bytes
    }

    void udpAndRistListenersTakeTheirPort()
    {
        QCOMPARE(StreamUrl::listenerPort(source(QStringLiteral("udp://@:5000"))), 5000);
        QCOMPARE(StreamUrl::listenerPort(source(QStringLiteral("rist://@:6000"))), 6000);
        QCOMPARE(StreamUrl::listenerPort(source(QStringLiteral("udp://0.0.0.0:5001"))), 5001);
        QCOMPARE(StreamUrl::listenerPort(source(QStringLiteral("rist://10.0.0.2:6000"))), -1); // chama
        QCOMPARE(StreamUrl::listenerPort(source(QStringLiteral("rtmp://servidor:1935/live"))), -1);

        Input srt = streamInput(source(QStringLiteral("srt://0.0.0.0:9000")));
        Input udp = streamInput(source(QStringLiteral("udp://@:9000")));
        udp.id = 8;
        const QList<Input> inputs{srt, udp};
        const Input *taken = StreamUrl::portTakenBy(udp, inputs);
        QVERIFY(taken);
        QCOMPARE(taken->id, srt.id);
        QCOMPARE(StreamUrl::freeListenerPort(9000, {srt}), 9001);
    }

    void withPortKeepsServerAndParameters()
    {
        QCOMPARE(StreamUrl::withPort(QStringLiteral("srt://192.168.0.5:9000?streamid=igreja-centro"), 9001),
                 QStringLiteral("srt://192.168.0.5:9001?streamid=igreja-centro"));
    }

    void srtAddressEditingKeepsParameters()
    {
        const QString url = QStringLiteral("srt://192.168.0.5:9000?streamid=sala&foo=1");
        QCOMPARE(SrtAddress::withPort(url, 9100), QStringLiteral("srt://192.168.0.5:9100?streamid=sala&foo=1"));
        QCOMPARE(SrtAddress::withHost(url, QStringLiteral("10.0.0.2")),
                 QStringLiteral("srt://10.0.0.2:9000?streamid=sala&foo=1"));
        // O formato que o 4clip mostra a quem envia: servidor e porta juntos.
        QCOMPARE(SrtAddress::withHost(url, QStringLiteral("10.0.0.2:7000")),
                 QStringLiteral("srt://10.0.0.2:7000?streamid=sala&foo=1"));
        QCOMPARE(SrtAddress::withHost(url, QStringLiteral("10.0.0.2:")), QStringLiteral("srt://10.0.0.2:9000?streamid=sala&foo=1"));
        QCOMPARE(SrtAddress::withHost(QStringLiteral("srt://:9000"), QStringLiteral("192.168.")),
                 QStringLiteral("srt://192.168.:9000"));
        QCOMPARE(SrtAddress::forMode(url, StreamSource::SrtMode::Listener),
                 QStringLiteral("srt://0.0.0.0:9000?streamid=sala&foo=1"));
        QCOMPARE(SrtAddress::forMode(url, StreamSource::SrtMode::Caller), QStringLiteral("srt://:9000?streamid=sala&foo=1"));
        QCOMPARE(SrtAddress::streamIdOf(url), QStringLiteral("sala"));
        const QString withId = SrtAddress::withStreamId(QStringLiteral("srt://:9000"), QStringLiteral("igreja centro"));
        QCOMPARE(SrtAddress::streamIdOf(withId), QStringLiteral("igreja centro"));
        QCOMPARE(SrtAddress::withStreamId(url, QString()), QStringLiteral("srt://192.168.0.5:9000?foo=1"));
    }

    void pastedSrtUrlChoosesTheMode()
    {
        StreamSource stream; // listener por padrão
        stream.setPastedUrl(QStringLiteral(" srt://servidor.igreja.org:9000 "));
        QCOMPARE(stream.url, QStringLiteral("srt://servidor.igreja.org:9000"));
        QCOMPARE(stream.srtMode, StreamSource::SrtMode::Caller);
        QCOMPARE(StreamUrl::problem(stream, {}), QString());
        stream.setPastedUrl(QStringLiteral("srt://0.0.0.0:9000"));
        QCOMPARE(stream.srtMode, StreamSource::SrtMode::Listener);
        stream.srtMode = StreamSource::SrtMode::Caller;
        stream.setPastedUrl(QStringLiteral("rtmp://servidor/live/chave")); // outros protocolos: só o endereço
        QCOMPARE(stream.srtMode, StreamSource::SrtMode::Caller);
    }

    void pastedModeParameterWins()
    {
        QCOMPARE(SrtAddress::modeOf(QStringLiteral("srt://192.168.0.10:9000?mode=listener")),
                 StreamSource::SrtMode::Listener);
        QCOMPARE(SrtAddress::modeOf(QStringLiteral("srt://0.0.0.0:9000?mode=caller")), StreamSource::SrtMode::Caller);
        QCOMPARE(SrtAddress::modeOf(QStringLiteral("srt://192.168.0.10:9000?mode=CALLER")),
                 StreamSource::SrtMode::Caller);
        // Sem "mode" (ou com um valor desconhecido), vale a regra do servidor.
        QCOMPARE(SrtAddress::modeOf(QStringLiteral("srt://192.168.0.10:9000")), StreamSource::SrtMode::Caller);
        QCOMPARE(SrtAddress::modeOf(QStringLiteral("srt://:9000?mode=rendezvous")), StreamSource::SrtMode::Listener);
        StreamSource stream;
        stream.srtMode = StreamSource::SrtMode::Caller;
        stream.setPastedUrl(QStringLiteral("srt://192.168.0.10:9000?mode=listener"));
        QCOMPARE(stream.srtMode, StreamSource::SrtMode::Listener);
    }

    void listenHostEditingKeepsPortAndParameters()
    {
        QCOMPARE(SrtAddress::withListenHost(QStringLiteral("srt://0.0.0.0:9000?streamid=a"), QStringLiteral("192.168.0.10")),
                 QStringLiteral("srt://192.168.0.10:9000?streamid=a"));
        QCOMPARE(SrtAddress::withListenHost(QStringLiteral("srt://192.168.0.10:9000?streamid=a"), QString()),
                 QStringLiteral("srt://0.0.0.0:9000?streamid=a"));
        QCOMPARE(SrtAddress::listenHostOf(QStringLiteral("srt://0.0.0.0:9000")), QString());
        QCOMPARE(SrtAddress::listenHostOf(QStringLiteral("srt://[::]:9000")), QString());
        QCOMPARE(SrtAddress::listenHostOf(QStringLiteral("srt://:9000")), QString());
        QCOMPARE(SrtAddress::listenHostOf(QStringLiteral("srt://192.168.0.10:9000")), QStringLiteral("192.168.0.10"));
    }

    void listenerHostOnlyForListeners()
    {
        QCOMPARE(StreamUrl::listenerHost(source(QStringLiteral("srt://0.0.0.0:9000"))), QString());
        QCOMPARE(StreamUrl::listenerHost(source(QStringLiteral("srt://192.168.0.10:9000"))), QStringLiteral("192.168.0.10"));
        QCOMPARE(StreamUrl::listenerHost(source(QStringLiteral("srt://192.168.0.10:9000"), StreamSource::SrtMode::Caller)),
                 QString());
        QCOMPARE(StreamUrl::listenerHost(source(QStringLiteral("udp://@:5000"))), QString());
    }

    void receiveAudioDefaultsOnAndRoundTrips()
    {
        QVERIFY(StreamSource::fromSettings({}).receiveAudio); // preset antigo, sem a chave: com som
        StreamSource stream = StreamSource::listenerDefault();
        QVERIFY(stream.receiveAudio);
        stream.receiveAudio = false;
        QCOMPARE(StreamSource::fromSettings(stream.toSettings()), stream);
    }

    void connectionSettingsIgnoreReceiveAudio()
    {
        StreamSource stream = StreamSource::listenerDefault();
        const QVariantMap withSound = stream.toSettings();
        stream.receiveAudio = false;
        const QVariantMap silent = stream.toSettings();
        QVERIFY(withSound != silent);
        QCOMPARE(StreamSource::connectionSettings(withSound), StreamSource::connectionSettings(silent));
        QVERIFY(StreamSource::receiveAudioChanged(withSound, silent));
        QVERIFY(!StreamSource::receiveAudioChanged(withSound, {})); // ausente = ligado
        stream.url = StreamUrl::listenerUrl(9001);
        QVERIFY(StreamSource::connectionSettings(stream.toSettings()) != StreamSource::connectionSettings(silent));
    }

    void draftPreviewIgnoresReceiveAudio()
    {
        Input input = streamInput(source(QStringLiteral("srt://:9000")));
        Input silent = input;
        silent.settings.insert(QStringLiteral("receiveAudio"), false);
        QVERIFY(DraftPreview::sameSource(input, silent)); // o rascunho já é mudo
    }

    void redactAllHidesKeysInsideLogLines()
    {
        const QString line = QStringLiteral("MP: Failed to open media: 'rtmp://servidor:1935/live/CHAVE' e "
                                            "https://cdn/x.m3u8?token=abc; arquivo /Users/x/video.mp4");
        const QString logged = StreamUrl::redactAll(line);
        QVERIFY2(!logged.contains(QStringLiteral("CHAVE")) && !logged.contains(QStringLiteral("token")), qPrintable(logged));
        QVERIFY(logged.contains(QStringLiteral("'rtmp://servidor:1935'")));
        QVERIFY(logged.contains(QStringLiteral("/Users/x/video.mp4")));
        QCOMPARE(StreamUrl::redactAll(QStringLiteral("sem endereço")), QStringLiteral("sem endereço"));
    }

    void presetWithBadValuesLoadsButDoesNotOpen()
    {
        const QByteArray json = R"({"fourclip":1,"name":"À mão","inputs":[
            {"id":1,"name":"Sala","kind":"Stream","settings":{"url":"ftp://x","latencyMs":-5}}]})";
        Project loaded;
        QString error;
        QVERIFY2(ProjectSerializer::fromJson(json, &loaded, &error), qPrintable(error));
        const StreamSource stream = StreamSource::fromSettings(loaded.inputs.first().settings);
        QCOMPARE(stream.latencyMs, StreamSource::MinLatencyMs); // não chega negativo ao motor
        QVERIFY(!StreamUrl::problem(stream, {}).isEmpty());   // o motor mostra placeholder
    }

    void streamsWeighLikeCameras()
    {
        QVERIFY(InputKind::bringsLiveFrames(InputKind::Stream));
        QVERIFY(InputKind::bringsLiveFrames(InputKind::Camera));
        QVERIFY(!InputKind::bringsLiveFrames(InputKind::Image));
    }

    void labelsForTheCard()
    {
        QCOMPARE(StreamUrl::label(source(QStringLiteral("srt://0.0.0.0:9000"))), QStringLiteral("SRT · recebe na porta 9000"));
        QCOMPARE(StreamUrl::label(source(QStringLiteral("srt://192.168.0.10:9000"))),
                 QStringLiteral("SRT · recebe em 192.168.0.10, porta 9000"));
        QCOMPARE(StreamUrl::label(source(QStringLiteral("srt://192.168.0.20:9000"), StreamSource::SrtMode::Caller)),
                 QStringLiteral("SRT · 192.168.0.20:9000"));
        QCOMPARE(StreamUrl::label(source(QStringLiteral("rtmp://servidor.igreja/live/chave"))),
                 QStringLiteral("RTMP · servidor.igreja"));
    }

    void redactedHidesKeysAndQuery()
    {
        const QString logged = StreamUrl::redacted(QStringLiteral("rtmp://user:senha@servidor:1935/live/CHAVE?token=x"));
        QCOMPARE(logged, QStringLiteral("rtmp://servidor:1935"));
    }

    void draftBuildsStreamInputWithDetailAndSecret()
    {
        const QVariantMap draft{
            {QStringLiteral("kind"), int(InputKind::Stream)},
            {QStringLiteral("name"), QStringLiteral("Sala 2")},
            {QStringLiteral("settings"), StreamSource::listenerDefault().toSettings()},
            {QStringLiteral("passphrase"), Passphrase()},
        };
        const Input input = InputDraft::toInput(draft, 3);
        QCOMPARE(input.detail, QStringLiteral("SRT · recebe na porta 9000"));
        QCOMPARE(input.secret, Passphrase());
        QCOMPARE(InputDraft::validate(input), QString());

        const QVariantMap back = InputDraft::fromInput(input);
        QVERIFY(!back.contains(QStringLiteral("passphrase"))); // a senha não volta ao QML
        QCOMPARE(back.value(QStringLiteral("hasPassphrase")).toBool(), true);
        QVERIFY(InputDraft::changesSecret(draft));
        QVERIFY(!InputDraft::changesSecret(back));
    }

    void draftPreviewShowsStreamsAsCapture()
    {
        Input input = streamInput(source(QStringLiteral("srt://:9000")));
        QCOMPARE(DraftPreview::check(input).status, DraftPreview::Status::Ready);
        QCOMPARE(DraftPreview::feedOf(InputKind::Stream), DraftPreview::Feed::Capture);
        Input other = input;
        other.secret = Passphrase();
        QVERIFY(!DraftPreview::sameSource(input, other)); // trocar a senha refaz a conexão
        input.settings.insert(QStringLiteral("url"), QString());
        QCOMPARE(DraftPreview::check(input).status, DraftPreview::Status::Empty);
    }

    void draftListenerOnAPortInUseSharesThatInput()
    {
        Input existing = streamInput(source(QStringLiteral("srt://0.0.0.0:9000")));
        Input draft = streamInput(source(QStringLiteral("srt://:9000")));
        draft.id = NoInput;
        QCOMPARE(DraftPreview::sharedCapture(draft, {existing}), existing.id);
        draft.settings = source(QStringLiteral("srt://:9001")).toSettings();
        QCOMPARE(DraftPreview::sharedCapture(draft, {existing}), NoInput);
        draft.settings = source(QStringLiteral("srt://10.0.0.2:9000"), StreamSource::SrtMode::Caller).toSettings();
        QCOMPARE(DraftPreview::sharedCapture(draft, {existing}), NoInput); // caller não abre porta
    }

    void presetKeepsSettingsAndNeverThePassphrase()
    {
        StreamSource stream = source(QStringLiteral("srt://192.168.0.20:9000"), StreamSource::SrtMode::Caller);
        stream.latencyMs = 400;
        stream.reconnect = false;
        stream.receiveAudio = false;
        stream.buffering = StreamSource::Buffering::LowLatency;
        stream.secretId = QStringLiteral("abc");
        Project project;
        project.name = QStringLiteral("Evento");
        project.inputs = {streamInput(stream, Passphrase())};

        const QByteArray json = ProjectSerializer::toJson(project);
        QVERIFY(!json.contains("secreta"));
        QVERIFY(json.contains("\"Stream\""));

        Project loaded;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(json, &loaded, &error));
        QCOMPARE(loaded.inputs.size(), 1);
        QCOMPARE(loaded.inputs.first().kind, InputKind::Stream);
        QVERIFY(loaded.inputs.first().secret.isEmpty());
        QCOMPARE(StreamSource::fromSettings(loaded.inputs.first().settings), stream);

        // Listener numa interface só: o endereço vai no preset dentro do "url".
        project.inputs = {streamInput(source(QStringLiteral("srt://192.168.0.10:9000")))};
        QVERIFY(ProjectSerializer::fromJson(ProjectSerializer::toJson(project), &loaded, &error));
        QCOMPARE(StreamUrl::listenerHost(StreamSource::fromSettings(loaded.inputs.first().settings)),
                 QStringLiteral("192.168.0.10"));
    }

    void oldPresetWithNetworkInputStillLoads()
    {
        const QByteArray json = R"({"fourclip":1,"name":"Antigo","inputs":[
            {"id":1,"name":"Câmera NDI","kind":"Network","settings":{}}]})";
        Project loaded;
        QString error;
        QVERIFY2(ProjectSerializer::fromJson(json, &loaded, &error), qPrintable(error));
        QCOMPARE(loaded.inputs.size(), 1);
        QCOMPARE(loaded.inputs.first().kind, InputKind::Network);
    }

    void trackerConnectsGoesLiveAndLoses()
    {
        SignalTracker tracker;
        QCOMPARE(tracker.observe(0, 0), InputSignal::Connecting);
        QCOMPARE(tracker.observe(0, 10'000), InputSignal::Connecting); // nunca chegou nada: não "cai"
        QCOMPARE(tracker.observe(5, 10'100), InputSignal::Live);
        QCOMPARE(tracker.observe(5, 10'100 + SignalTracker::LostAfterMs - 1), InputSignal::Live);
        QCOMPARE(tracker.observe(5, 10'100 + SignalTracker::LostAfterMs), InputSignal::Lost);
        QCOMPARE(tracker.observe(6, 20'000), InputSignal::Live);
    }

    void trackerStartsOverWhenTheSourceIsRebuilt()
    {
        SignalTracker tracker;
        tracker.observe(40, 0);
        QCOMPARE(tracker.observe(0, 100), InputSignal::Connecting);
        QCOMPARE(tracker.observe(0, 100 + SignalTracker::LostAfterMs), InputSignal::Connecting);
    }
};

QTEST_GUILESS_MAIN(TestStreamInput)
#include "tst_streaminput.moc"
