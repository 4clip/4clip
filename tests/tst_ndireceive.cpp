#include "NdiDiscovery.h"
#include "NdiFinder.h"
#include "NdiReceiver.h"
#include "NdiRuntime.h"
#include "fakendi/FakeNdiControl.h"

#include <QTest>

#include <memory>

using namespace fourclip;
using fourclip::test::FakeNdiControl;
using fourclip::test::FakeNdiReceive;

namespace {

const QString FakeNdi = QStringLiteral(FOURCLIP_FAKE_NDI);
const QString Camera = QStringLiteral("PULPITO-CAM (Câmera 1)");
const QString Lyrics = QStringLiteral("NOTEBOOK-MIDIA (Letras)");
const QString CameraAddress = QStringLiteral("192.168.0.21:5961");
constexpr std::uint32_t CaptureMs = 100;
constexpr int DiscoveryTimeoutMs = 3 * NdiDiscovery::PollMs;

// Guarda o que chegou de um capture.
class RecordingSink final : public NdiFrameSink
{
public:
    int videos = 0;
    int audios = 0;
    int lastWidth = 0;
    std::int32_t lastFourCc = 0;
    int lastChannels = 0;

    void receiveVideo(const ndi::VideoFrameV2 &frame) override
    {
        ++videos;
        lastWidth = frame.xres;
        lastFourCc = frame.fourCc;
    }
    void receiveAudio(const ndi::AudioFrameV3 &frame) override
    {
        ++audios;
        lastChannels = frame.channels;
    }
};

} // namespace

// Busca e recepção NDI (NdiFinder, NdiDiscovery, NdiReceiver) com o runtime falso, sem a libobs:
// a lista de fontes, o aviso só quando muda, quadros entregues e sempre devolvidos, banda e tally.
class TestNdiReceive : public QObject
{
    Q_OBJECT

private:
    FakeNdiControl fake{FakeNdi};
    std::unique_ptr<NdiRuntime> runtime;

    const ndi::NdiApi &api() const { return *runtime->api(); }

private slots:
    void init()
    {
        QVERIFY(fake.loaded());
        fake.reset();
        runtime = std::make_unique<NdiRuntime>(QStringList{FakeNdi});
        QCOMPARE(runtime->state(), RuntimeState::Ready);
    }

    void cleanup() { runtime.reset(); }

    void readyRuntimeHasTheInputFunctions()
    {
        QVERIFY(api().findCreate && api().findSources && api().findDestroy);
        QVERIFY(api().recvCreate && api().recvCapture && api().recvDestroy && api().recvSetTally);
        QVERIFY(api().recvFreeVideo && api().recvFreeAudio && api().recvFreeMetadata);
    }

    void finderCopiesTheSourcesOnTheNetwork()
    {
        fake.setSources({{Camera, CameraAddress}, {Lyrics, QString()}});
        {
            const auto finder = NdiFinder::create(api());
            QVERIFY(finder);
            const NdiSourceList sources = finder->sources();
            QCOMPARE(sources.size(), 2);
            QVERIFY(sources.at(0) == (NdiSourceInfo{Camera, CameraAddress}));
            QVERIFY(sources.at(1) == (NdiSourceInfo{Lyrics, QString()}));
        }
        QCOMPARE(fake.findersCreated(), 1);
        QCOMPARE(fake.findersDestroyed(), 1);
    }

    void discoveryAnnouncesTheFirstListAndThenOnlyChanges()
    {
        fake.setSources({{Camera, CameraAddress}});
        QList<NdiSourceList> announced;
        NdiDiscovery discovery(api(), [&announced](const NdiSourceList &sources) { announced.append(sources); });
        discovery.start();
        QVERIFY(discovery.active());
        QVERIFY(announced.isEmpty()); // na fila do Qt, não durante o start
        QTRY_COMPARE_WITH_TIMEOUT(announced.size(), 1, DiscoveryTimeoutMs);
        QCOMPARE(announced.first().size(), 1);

        QTest::qWait(NdiDiscovery::PollMs + NdiDiscovery::PollMs / 2);
        QCOMPARE(announced.size(), 1); // mesma lista: sem aviso

        fake.setSources({{Camera, CameraAddress}, {Lyrics, QString()}});
        QTRY_COMPARE_WITH_TIMEOUT(announced.size(), 2, DiscoveryTimeoutMs);
        QCOMPARE(announced.last().size(), 2);
    }

    void stoppingDestroysTheFinderAndRestartingAnnouncesAgain()
    {
        int announcements = 0;
        NdiDiscovery discovery(api(), [&announcements](const NdiSourceList &) { ++announcements; });
        discovery.start();
        discovery.start(); // já ligada: nada novo
        QCOMPARE(fake.findersCreated(), 1);
        QTRY_COMPARE_WITH_TIMEOUT(announcements, 1, DiscoveryTimeoutMs);

        discovery.stop();
        QVERIFY(!discovery.active());
        QCOMPARE(fake.findersDestroyed(), 1);

        discovery.start();
        QTRY_COMPARE_WITH_TIMEOUT(announcements, 2, DiscoveryTimeoutMs); // lista vazia, mas avisada
        QCOMPARE(fake.findersCreated(), 2);
    }

    void receiverDeliversAndAlwaysFreesTheFrames()
    {
        fake.setSources({{Camera, CameraAddress}});
        RecordingSink sink;
        {
            const auto receiver = NdiReceiver::create(api(), Camera, ndi::BandwidthHighest);
            QVERIFY(receiver);
            QCOMPARE(fake.lastReceiverSource(), Camera);
            for (int round = 0; round < 6; ++round)
                receiver->capture(CaptureMs, sink);
        }
        QCOMPARE(sink.videos, 3);
        QCOMPARE(sink.audios, 3);
        QCOMPARE(sink.lastFourCc, std::int32_t(ndi::FourCcUyvy));
        QCOMPARE(sink.lastWidth, 64);
        QCOMPARE(sink.lastChannels, 2);
        const FakeNdiReceive receive = fake.receive();
        QCOMPARE(receive.receiversCreated, 1);
        QCOMPARE(receive.receiversDestroyed, 1);
        QCOMPARE(receive.videoFreed, receive.videoCaptured);
        QCOMPARE(receive.audioFreed, receive.audioCaptured);
        QCOMPARE(receive.color, int(ndi::ColorUyvyBgra));
        QCOMPARE(receive.allowVideoFields, false);
    }

    void sourceOffTheNetworkSendsNothing()
    {
        RecordingSink sink;
        const auto receiver = NdiReceiver::create(api(), Lyrics, ndi::BandwidthHighest);
        QVERIFY(receiver);
        QCOMPARE(receiver->capture(CaptureMs, sink), ndi::FrameNone);
        QCOMPARE(sink.videos + sink.audios, 0);
    }

    void bandwidthAndTallyReachTheRuntime()
    {
        const auto receiver = NdiReceiver::create(api(), Camera, ndi::BandwidthLowest);
        QVERIFY(receiver);
        QCOMPARE(fake.receive().bandwidth, int(ndi::BandwidthLowest));

        receiver->setTally({true, false});
        FakeNdiReceive receive = fake.receive();
        QCOMPARE(receive.tallyCalls, 1);
        QVERIFY(receive.tallyProgram);
        QVERIFY(!receive.tallyPreview);

        receiver->setTally({false, true});
        receive = fake.receive();
        QVERIFY(!receive.tallyProgram);
        QVERIFY(receive.tallyPreview);
    }
};

QTEST_GUILESS_MAIN(TestNdiReceive)
#include "tst_ndireceive.moc"
