#include "NdiSource.h"
#include "NetworkAudio.h"
#include "StreamSource.h"

#include <QTest>

using namespace fourclip;

// Configuração do input NDI no domínio: chaves em Input::settings, padrões de preset antigo ou
// editado à mão, o motivo de não abrir e o som da fonte (NetworkAudio, junto com o Stream).
class TestNdiSource : public QObject
{
    Q_OBJECT

private slots:
    void emptySettingsUseTheDefaults()
    {
        const NdiSource source = NdiSource::fromSettings({});
        QVERIFY(source.ndiName.isEmpty());
        QCOMPARE(source.bandwidth, NdiSource::Bandwidth::High);
        QVERIFY(source.receiveAudio);
        QVERIFY(source.tally);
    }

    void settingsRoundTrip()
    {
        NdiSource source;
        source.ndiName = QStringLiteral("PULPITO-CAM (Câmera 1)");
        source.bandwidth = NdiSource::Bandwidth::Low;
        source.receiveAudio = false;
        source.tally = false;
        const QVariantMap settings = source.toSettings();
        QCOMPARE(settings.value(QStringLiteral("ndiName")).toString(), source.ndiName);
        QCOMPARE(settings.value(QStringLiteral("bandwidth")).toString(), QStringLiteral("low"));
        QCOMPARE(settings.value(QStringLiteral("receiveAudio")).toBool(), false);
        QCOMPARE(settings.value(QStringLiteral("tally")).toBool(), false);
        QCOMPARE(NdiSource::fromSettings(settings), source);
    }

    void highBandwidthIsWrittenAsHigh()
    {
        QCOMPARE(NdiSource().toSettings().value(QStringLiteral("bandwidth")).toString(), QStringLiteral("high"));
    }

    void unknownBandwidthFallsBackToHigh()
    {
        const QVariantMap settings{{QStringLiteral("bandwidth"), QStringLiteral("média")}};
        QCOMPARE(NdiSource::fromSettings(settings).bandwidth, NdiSource::Bandwidth::High);
    }

    void nameIsTrimmed()
    {
        const QVariantMap settings{{QStringLiteral("ndiName"), QStringLiteral("  SALA-2 (4clip 1) ")}};
        QCOMPARE(NdiSource::fromSettings(settings).ndiName, QStringLiteral("SALA-2 (4clip 1)"));
    }

    void withoutSourceThereIsAProblem()
    {
        QVERIFY(!NdiSource().problem().isEmpty());
        NdiSource blank;
        blank.ndiName = QStringLiteral("   ");
        QVERIFY(!blank.problem().isEmpty());
    }

    void withSourceThereIsNoProblem()
    {
        NdiSource source;
        source.ndiName = QStringLiteral("NOTEBOOK-MIDIA (Letras)");
        QVERIFY(source.problem().isEmpty());
    }

    void networkAudioFollowsTheSourceSettings()
    {
        Input ndi;
        ndi.kind = InputKind::Network;
        QVERIFY(NetworkAudio::received(ndi)); // preset sem a chave: ligado
        NdiSource quiet;
        quiet.receiveAudio = false;
        ndi.settings = quiet.toSettings();
        QVERIFY(!NetworkAudio::received(ndi));

        Input stream;
        stream.kind = InputKind::Stream;
        StreamSource silent;
        silent.receiveAudio = false;
        stream.settings = silent.toSettings();
        QVERIFY(!NetworkAudio::received(stream));

        Input video;
        video.kind = InputKind::Video;
        video.settings = quiet.toSettings(); // a chave não vale fora do Stream e do NDI
        QVERIFY(NetworkAudio::received(video));
    }

    // Uma regra só para "recebe pela rede" (sinal medido, Reconectar, som opcional).
    void onlyStreamAndNdiReceiveFromTheNetwork()
    {
        QVERIFY(InputKind::receivesFromNetwork(InputKind::Network));
        QVERIFY(InputKind::receivesFromNetwork(InputKind::Stream));
        QVERIFY(!InputKind::receivesFromNetwork(InputKind::Camera));
        QVERIFY(!InputKind::receivesFromNetwork(InputKind::Browser));
        QVERIFY(!InputKind::receivesFromNetwork(InputKind::Video));
    }
};

QTEST_GUILESS_MAIN(TestNdiSource)
#include "tst_ndisource.moc"
