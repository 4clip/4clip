#include "ObsEncoderScaling.h"
#include "ObsEncoders.h"
#include "ObsEngine.h"
#include "ObsVideoColor.h"

#include <QImage>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>
#include <memory>

#include <obs.h>

using namespace fourclip;

// Lote Vídeo com a libobs de verdade (só no build com FOURCLIP_WITH_LIBOBS; .app com a libobs
// dentro, como o tst_obsperformance): o espaço e a faixa de cor do preset chegam ao
// obs_video_info, e o encoder da transmissão em outra resolução escala na GPU com o filtro do
// preset. Sem a libobs iniciando nesta máquina, o teste é pulado.
class TestObsVideo : public QObject
{
    Q_OBJECT

private:
    static constexpr InputId PictureInput = 1;
    static constexpr int StreamStopMs = 10000;
    static inline const char *const PictureName = "Imagem do teste de cor";
    static inline const char *const StreamVideoEncoder = "4clip · transmissão (vídeo)";

    QTemporaryDir dir;
    std::unique_ptr<ObsEngine> engine;

    // Um input Imagem (não precisa de dispositivo), para conferir se a fonte dele é refeita.
    Project projectWithPicture() const
    {
        QImage picture(64, 36, QImage::Format_RGB32);
        picture.fill(QColor(30, 90, 200));
        const QString png = dir.filePath(QStringLiteral("cor.png"));
        picture.save(png);
        Input image;
        image.id = PictureInput;
        image.name = QString::fromUtf8(PictureName);
        image.kind = InputKind::Image;
        image.settings.insert(QStringLiteral("file"), png);
        Project project;
        project.inputs = {image};
        project.program = PictureInput;
        return project;
    }

    // As fontes da libobs com o nome do input Imagem (as privadas também entram em
    // obs_enum_all_sources). Uma refeita pode conviver um instante com a anterior.
    static QList<obs_source_t *> pictureSources()
    {
        QList<obs_source_t *> found;
        obs_enum_all_sources(
            [](void *data, obs_source_t *source) {
                if (qstrcmp(obs_source_get_name(source), PictureName) == 0
                    && qstrcmp(obs_source_get_id(source), "image_source") == 0)
                    static_cast<QList<obs_source_t *> *>(data)->append(source);
                return true;
            },
            &found);
        return found;
    }

    static bool onlySource(obs_weak_source_t *weak)
    {
        const QList<obs_source_t *> sources = pictureSources();
        return sources.size() == 1 && obs_weak_source_references_source(weak, sources.first());
    }

    static bool hasAnotherSource(obs_weak_source_t *weak)
    {
        const QList<obs_source_t *> sources = pictureSources();
        return std::any_of(sources.cbegin(), sources.cend(),
                           [weak](obs_source_t *source) { return !obs_weak_source_references_source(weak, source); });
    }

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
        return ObsEncoders::createVideo(OutputEncoding{}, "4clip · teste de escala", obs_get_video());
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QString error;
        engine = ObsEngine::create(&error);
        if (!engine)
            QSKIP(qPrintable(QStringLiteral("libobs não iniciou: %1").arg(error)));
        engine->loadProject(projectWithPicture());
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

    // obs_reset_video joga fora a fila de tarefas de vídeo: uma captura de miniatura enfileirada
    // nessa hora não pode ficar presa. Trocas em vários momentos do ciclo de 200 ms, e as
    // miniaturas ainda chegam depois.
    void thumbnailsSurviveVideoResets()
    {
        constexpr int Resets = 24;
        constexpr int StepMs = 37; // anda pelo ciclo das miniaturas
        constexpr int ThumbnailWaitMs = 3000;
        engine->setThumbnailKeys({ProgramThumbnailKey, PictureInput});
        for (int round = 0; round < Resets; ++round) {
            QTest::qWait((round * StepMs) % 200);
            const bool rec601 = round % 2 == 0;
            engine->setVideoFormat(rec601 ? withColor(VideoColor::Space::Rec601, VideoColor::Range::Full)
                                          : VideoFormat{},
                                   {});
        }
        engine->setVideoFormat(VideoFormat{}, {});
        QSignalSpy thumbnails(engine.get(), &Engine::thumbnailReady);
        QVERIFY(thumbnails.wait(ThumbnailWaitMs));
        engine->setThumbnailKeys({});
    }

    // Só a cor: o vídeo é refeito, mas a fonte do input é a mesma (mídias não recomeçam). Outra
    // resolução refaz a fonte.
    void colorChangeKeepsTheSources()
    {
        const QList<Input> inputs = projectWithPicture().inputs;
        const QList<obs_source_t *> sources = pictureSources();
        QCOMPARE(sources.size(), 1);
        OBSWeakSourceAutoRelease before = obs_source_get_weak_source(sources.first());
        engine->setVideoFormat(withColor(VideoColor::Space::Rec601, VideoColor::Range::Full), inputs);
        QCOMPARE(currentVideo().range, VIDEO_RANGE_FULL);
        QVERIFY(onlySource(before));

        engine->setVideoFormat({1280, 720, 30.0, {VideoColor::Space::Rec601, VideoColor::Range::Full}}, inputs);
        QCOMPARE(currentVideo().base_width, 1280u);
        QVERIFY(hasAnotherSource(before));
        engine->setVideoFormat(VideoFormat{}, inputs);
    }

    // A escala da transmissão segue o filtro do processamento do preset (ObsEngine →
    // ObsStreamer → encoder). O servidor é uma porta fechada em 127.0.0.1: nada sai da máquina, e
    // o encoder existe desde o começo da tentativa.
    void streamEncoderScalesWithTheChosenFilter()
    {
        VideoProcessing processing;
        processing.scaleQuality = VideoProcessing::ScaleQuality::Lanczos;
        engine->setVideoProcessing(processing, {});
        StreamTarget target;
        target.name = QStringLiteral("Local");
        target.server = QStringLiteral("rtmp://127.0.0.1:1/live");
        target.key = QStringLiteral("teste");
        target.width = 1280;
        target.height = 720;
        target.hardwareEncoder = false;
        target.reconnect = false;
        engine->setStreamTargets({target});
        QSignalSpy state(engine.get(), &Engine::streamingStateChanged);
        engine->setStreaming(true);

        OBSEncoderAutoRelease encoder = obs_get_encoder_by_name(StreamVideoEncoder);
        if (!encoder)
            QSKIP("A libobs não começou a transmissão local nesta máquina");
        QCOMPARE(obs_encoder_get_scale_type(encoder), OBS_SCALE_LANCZOS);
        QCOMPARE(obs_encoder_get_width(encoder), 1280u);
        // A porta fechada derruba a tentativa: espera a saída parar de vez antes de seguir.
        QTRY_VERIFY_WITH_TIMEOUT(!state.isEmpty() && !state.last().first().toBool(), StreamStopMs);
        engine->setVideoProcessing(VideoProcessing{}, {});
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
