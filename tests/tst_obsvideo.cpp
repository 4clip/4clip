#include "ObsEncoderScaling.h"
#include "ObsEncoders.h"
#include "ObsEngine.h"
#include "ObsVideoColor.h"

#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>

#include <memory>

#include <obs.h>

using namespace take;

// Lote Vídeo com a libobs de verdade (só no build com TAKE_WITH_LIBOBS; .app com a libobs
// dentro, como o tst_obsperformance): o espaço e a faixa de cor do preset chegam ao
// obs_video_info, e o encoder da transmissão em outra resolução escala na GPU com o filtro do
// preset. Sem a libobs iniciando nesta máquina, o teste é pulado.
class TestObsVideo : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<ObsEngine> engine;

    static VideoFormat withColor(VideoColor::Space space, VideoColor::Range range)
    {
        return {1920, 1080, 30.0, {space, range}};
    }

    static obs_video_info currentVideo()
    {
        obs_video_info ovi{};
        obs_get_video_info(&ovi);
        return ovi;
    }

    // Encoder da gravação ligado ao vídeo do program, sem iniciar (a escala só vale antes).
    static OBSEncoderAutoRelease idleEncoder()
    {
        return ObsEncoders::createVideo(OutputEncoding{}, "Take · teste de escala", obs_get_video());
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QString error;
        engine = ObsEngine::create(&error);
        if (!engine)
            QSKIP(qPrintable(QStringLiteral("libobs não iniciou: %1").arg(error)));
        engine->loadProject(Project{});
    }

    void cleanupTestCase() { engine.reset(); }

    void startsInRec709Limited()
    {
        const obs_video_info ovi = currentVideo();
        QCOMPARE(ovi.colorspace, VIDEO_CS_709);
        QCOMPARE(ovi.range, VIDEO_RANGE_PARTIAL);
    }

    void colorMapsToLibobs()
    {
        QCOMPARE(ObsVideoColor::colorspace(VideoColor::Space::Rec709), VIDEO_CS_709);
        QCOMPARE(ObsVideoColor::colorspace(VideoColor::Space::Rec601), VIDEO_CS_601);
        QCOMPARE(ObsVideoColor::range(VideoColor::Range::Limited), VIDEO_RANGE_PARTIAL);
        QCOMPARE(ObsVideoColor::range(VideoColor::Range::Full), VIDEO_RANGE_FULL);
    }

    void colorChangeResetsVideo()
    {
        QSignalSpy confirmed(engine.get(), &Engine::videoFormatChanged);
        QSignalSpy errors(engine.get(), &Engine::errorOccurred);
        engine->setVideoFormat(withColor(VideoColor::Space::Rec601, VideoColor::Range::Full), {});
        QCOMPARE(errors.count(), 0);
        QCOMPARE(confirmed.count(), 1);

        obs_video_info ovi = currentVideo();
        QCOMPARE(ovi.colorspace, VIDEO_CS_601);
        QCOMPARE(ovi.range, VIDEO_RANGE_FULL);
        QCOMPARE(ovi.base_width, 1920u); // o quadro não mudou

        engine->setVideoFormat(VideoFormat{}, {});
        ovi = currentVideo();
        QCOMPARE(ovi.colorspace, VIDEO_CS_709);
        QCOMPARE(ovi.range, VIDEO_RANGE_PARTIAL);
    }

    void otherResolutionScalesOnGpuWithChosenFilter()
    {
        OBSEncoderAutoRelease encoder = idleEncoder();
        if (!encoder)
            QSKIP("Sem encoder de vídeo nesta libobs");
        ObsEncoderScaling::apply(encoder, 1280, 720, OBS_SCALE_LANCZOS);
        QVERIFY(obs_encoder_scaling_enabled(encoder));
        QVERIFY(obs_encoder_gpu_scaling_enabled(encoder));
        QCOMPARE(obs_encoder_get_scale_type(encoder), OBS_SCALE_LANCZOS);
        QCOMPARE(obs_encoder_get_width(encoder), 1280u);
        QCOMPARE(obs_encoder_get_height(encoder), 720u);
    }

    void sameResolutionHasNoScaling()
    {
        OBSEncoderAutoRelease encoder = idleEncoder();
        if (!encoder)
            QSKIP("Sem encoder de vídeo nesta libobs");
        ObsEncoderScaling::apply(encoder, 1920, 1080, OBS_SCALE_LANCZOS);
        QVERIFY(!obs_encoder_scaling_enabled(encoder));
        QVERIFY(!obs_encoder_gpu_scaling_enabled(encoder));
        QCOMPARE(obs_encoder_get_width(encoder), 1920u);
    }

    void invalidResolutionHasNoScaling()
    {
        OBSEncoderAutoRelease encoder = idleEncoder();
        if (!encoder)
            QSKIP("Sem encoder de vídeo nesta libobs");
        ObsEncoderScaling::apply(encoder, 0, 720, OBS_SCALE_BILINEAR);
        ObsEncoderScaling::apply(nullptr, 1280, 720, OBS_SCALE_BILINEAR); // não quebra
        QVERIFY(!obs_encoder_scaling_enabled(encoder));
        QVERIFY(!obs_encoder_gpu_scaling_enabled(encoder));
    }
};

QTEST_MAIN(TestObsVideo)
#include "tst_obsvideo.moc"
