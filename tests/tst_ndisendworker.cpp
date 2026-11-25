#include "NdiFrames.h"
#include "NdiRuntime.h"
#include "NdiSendWorker.h"
#include "NdiSender.h"
#include "fakendi/FakeNdiControl.h"

#include <QElapsedTimer>
#include <QTest>

#include <algorithm>
#include <memory>
#include <vector>

using namespace fourclip;
using fourclip::test::FakeNdiAudio;
using fourclip::test::FakeNdiControl;
using fourclip::test::FakeNdiVideo;

namespace {

const QString FakeNdi = QStringLiteral(FOURCLIP_FAKE_NDI);
const QString SenderName = QStringLiteral("4clip 3");

constexpr int Width = 64;
constexpr int Height = 36;
constexpr int Padding = 32; // sobra no fim de cada linha, como no linesize da libobs
constexpr int SampleRate = 48000;
constexpr int NonBlockingMs = 500;

NdiVideoFormat smallUyvy()
{
    NdiVideoFormat format;
    format.width = Width;
    format.height = Height;
    format.fourCc = ndi::FourCcUyvy;
    format.frameRateN = 30000;
    format.frameRateD = 1001;
    return format;
}

// Um quadro com linhas mais longas que a imagem: cada linha tem o número dela em todos os
// bytes, e a sobra tem 0xFF (não pode chegar ao NDI).
struct PaddedPicture
{
    std::vector<std::uint8_t> bytes;
    NdiVideoPicture picture;

    explicit PaddedPicture(const NdiVideoFormat &format, std::int64_t timestampNs = 0)
    {
        const int line = format.lineBytes() + Padding;
        bytes.assign(std::size_t(line) * std::size_t(format.height), 0xFF);
        for (int row = 0; row < format.height; ++row)
            std::fill_n(bytes.begin() + std::ptrdiff_t(row) * line, format.lineBytes(), std::uint8_t(row));
        picture.data = bytes.data();
        picture.lineBytes = line;
        picture.width = format.width;
        picture.height = format.height;
        picture.timestampNs = timestampNs;
    }
};

} // namespace

// NdiSendWorker e NdiSender com o runtime falso do NDI (sem libobs): o que chega ao
// send_video_v2 / send_audio_v3, a fila que descarta sem travar e o fim do sender.
class TestNdiSendWorker : public QObject
{
    Q_OBJECT

private:
    FakeNdiControl fake{FakeNdi};
    std::unique_ptr<NdiRuntime> runtime;

    std::unique_ptr<NdiSendWorker> startedWorker()
    {
        auto worker = std::make_unique<NdiSendWorker>(NdiSender::create(*runtime->api(), SenderName));
        worker->configureVideo(smallUyvy());
        worker->configureAudio(SampleRate);
        worker->start();
        return worker;
    }

private slots:
    void initTestCase()
    {
        QVERIFY(fake.loaded());
        runtime = std::make_unique<NdiRuntime>(QStringList{FakeNdi});
        QCOMPARE(runtime->state(), RuntimeState::Ready);
    }

    void init() { fake.reset(); }

    void cleanup() { fake.holdVideo(false); }

    void cleanupTestCase() { runtime.reset(); }

    void senderUsesTheGivenName()
    {
        const std::unique_ptr<NdiSender> sender = NdiSender::create(*runtime->api(), SenderName);
        QVERIFY(sender);
        QCOMPARE(fake.sendersCreated(), 1);
        QCOMPARE(fake.lastSenderName(), SenderName);
        QCOMPARE(sender->name(), SenderName);
        QCOMPARE(sender->networkName(), SenderName); // o falso anuncia o nome sem o computador
        QCOMPARE(sender->receivers(), 0);
    }

    void videoFrameReachesTheSender()
    {
        const auto worker = startedWorker();
        PaddedPicture frame(smallUyvy(), 123'456'700);
        QVERIFY(worker->pushVideo(frame.picture));
        QTRY_COMPARE(fake.lastVideo().frames, 1);
        const FakeNdiVideo video = fake.lastVideo();
        QCOMPARE(video.xres, Width);
        QCOMPARE(video.yres, Height);
        QCOMPARE(video.fourCc, std::int32_t(ndi::FourCcUyvy));
        QCOMPARE(video.lineStrideBytes, Width * 2); // compacto: sem a sobra da libobs
        QCOMPARE(video.timecode, std::int64_t(1'234'567)); // unidades de 100 ns
        QCOMPARE(video.firstByte, 0);
        QCOMPARE(video.lastByte, Height - 1);
        QCOMPARE(worker->droppedVideo(), std::uint64_t(0));
    }

    void audioGoesAsPlanarFloat()
    {
        const auto worker = startedWorker();
        const std::vector<float> left(NdiSendWorker::AudioBlockFrames, 0.25f);
        const std::vector<float> right(NdiSendWorker::AudioBlockFrames, -0.5f);
        NdiAudioBlock block;
        block.planes[0] = left.data();
        block.planes[1] = right.data();
        block.frames = NdiSendWorker::AudioBlockFrames;
        block.timestampNs = 2'000;
        QVERIFY(worker->pushAudio(block));
        QTRY_COMPARE(fake.lastAudio().blocks, 1);
        const FakeNdiAudio audio = fake.lastAudio();
        QCOMPARE(audio.sampleRate, SampleRate);
        QCOMPARE(audio.channels, 2);
        QCOMPARE(audio.samples, NdiSendWorker::AudioBlockFrames);
        QCOMPARE(audio.fourCc, std::int32_t(ndi::FourCcFltp));
        QCOMPARE(audio.channelStrideBytes, NdiSendWorker::AudioBlockFrames * int(sizeof(float)));
        QCOMPARE(audio.timecode, std::int64_t(20));
        QCOMPARE(audio.firstLeft, 0.25f);
        QCOMPARE(audio.firstRight, -0.5f);
    }

    void fullQueueDropsWithoutBlocking()
    {
        fake.holdVideo(true);
        const auto worker = startedWorker();
        PaddedPicture frame(smallUyvy());
        QVERIFY(worker->pushVideo(frame.picture));
        QTRY_COMPARE(fake.heldVideo(), 1); // a thread de envio parou no primeiro quadro

        QElapsedTimer clock;
        clock.start();
        int accepted = 0;
        for (int i = 0; i < 10; ++i)
            accepted += worker->pushVideo(frame.picture) ? 1 : 0;
        QVERIFY2(clock.elapsed() < NonBlockingMs, qPrintable(QString::number(clock.elapsed())));
        QCOMPARE(accepted, NdiSendWorker::VideoBuffers - 1); // um buffer está no envio parado
        QCOMPARE(worker->droppedVideo(), std::uint64_t(10 - accepted));

        fake.holdVideo(false);
        QTRY_COMPARE(fake.lastVideo().frames, NdiSendWorker::VideoBuffers);
    }

    void pictureOutsideTheFormatIsDropped()
    {
        const auto worker = startedWorker();
        NdiVideoFormat other = smallUyvy();
        other.width = Width * 2;
        PaddedPicture frame(other);
        QVERIFY(!worker->pushVideo(frame.picture));
        QCOMPARE(worker->droppedVideo(), std::uint64_t(1));
    }

    void newFormatTakesEffect()
    {
        const auto worker = startedWorker();
        NdiVideoFormat bgra = smallUyvy();
        bgra.fourCc = ndi::FourCcBgra;
        worker->configureVideo(bgra);
        PaddedPicture frame(bgra);
        QVERIFY(worker->pushVideo(frame.picture));
        QTRY_COMPARE(fake.lastVideo().frames, 1);
        QCOMPARE(fake.lastVideo().fourCc, std::int32_t(ndi::FourCcBgra));
        QCOMPARE(fake.lastVideo().lineStrideBytes, Width * 4);
    }

    void stopJoinsTheThreadAndDestroysTheSender()
    {
        const auto worker = startedWorker();
        QVERIFY(worker->running());
        QCOMPARE(fake.sendersCreated(), 1);
        worker->stop();
        QVERIFY(!worker->running());
        QVERIFY(!worker->sender());
        QCOMPARE(fake.sendersDestroyed(), 1);
        PaddedPicture frame(smallUyvy());
        worker->pushVideo(frame.picture); // depois de parado não chega a lugar nenhum
        QTest::qWait(50);
        QCOMPARE(fake.lastVideo().frames, 0);
    }

    void oneSenderPerWorker()
    {
        {
            const auto first = startedWorker();
            const auto second = startedWorker();
            QCOMPARE(fake.sendersCreated(), 2);
        }
        QCOMPARE(fake.sendersDestroyed(), 2);
    }
};

QTEST_GUILESS_MAIN(TestNdiSendWorker)
#include "tst_ndisendworker.moc"
