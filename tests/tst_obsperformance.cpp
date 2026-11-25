#include "ObsEngine.h"

#include <QImage>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

#include <obs.h>

using namespace fourclip;

// Teste de desempenho com a libobs de verdade (só no build com FOURCLIP_WITH_LIBOBS; o teste é um
// .app com a libobs dentro): um formato curto mede (GPU, encoder ligado, também em ProRes), cancelar e trocar o formato do projeto
// interrompem, e no fim nenhum encoder fica ligado. Sem a libobs iniciando, o teste é pulado.
class TestObsPerformance : public QObject
{
    Q_OBJECT

private:
    static constexpr int ShortSeconds = 2;
    static constexpr int FinishTimeoutMs = 20000;
    static constexpr int ReloadRounds = 150;
    static constexpr int ReloadPauseMs = 7;

    QTemporaryDir dir;
    std::unique_ptr<ObsEngine> engine;

    Project project(const VideoFormat &format = {}) const
    {
        Input image;
        image.id = 1;
        image.name = QStringLiteral("Imagem");
        image.kind = InputKind::Image;
        image.settings.insert(QStringLiteral("file"), dir.filePath(QStringLiteral("azul.png")));
        Project result;
        result.name = QStringLiteral("Teste");
        result.inputs = {image};
        result.program = 1;
        result.format = format;
        return result;
    }

    static PerformanceTestRequest request(QList<VideoFormat> formats,
                                          RecordingTarget::Codec codec = RecordingTarget::Codec::H264)
    {
        return {std::move(formats), ShortSeconds, OutputEncoding{codec, 4000, 160, AudioMixes::Master}};
    }

    static QSize programSize()
    {
        obs_video_info ovi{};
        obs_get_video_info(&ovi);
        return {int(ovi.base_width), int(ovi.base_height)};
    }

    FormatMeasurement runOne(const VideoFormat &format, RecordingTarget::Codec codec)
    {
        QSignalSpy measured(engine.get(), &Engine::performanceTestMeasured);
        QSignalSpy finished(engine.get(), &Engine::performanceTestFinished);
        engine->startPerformanceTest(request({format}, codec));
        if (!finished.wait(FinishTimeoutMs) || measured.size() != 1)
            return {};
        return measured.first().first().value<FormatMeasurement>();
    }

    static int activeVideoEncoders()
    {
        int count = 0;
        obs_enum_encoders(
            [](void *data, obs_encoder_t *encoder) {
                if (obs_encoder_get_type(encoder) == OBS_ENCODER_VIDEO && obs_encoder_active(encoder))
                    ++*static_cast<int *>(data);
                return true;
            },
            &count);
        return count;
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(dir.isValid());
        QImage picture(320, 180, QImage::Format_RGB32);
        picture.fill(QColor(30, 90, 200));
        QVERIFY(picture.save(dir.filePath(QStringLiteral("azul.png"))));
        QString error;
        engine = ObsEngine::create(&error);
        if (!engine)
            QSKIP(qPrintable(QStringLiteral("libobs não iniciou: %1").arg(error)));
        engine->loadProject(project());
        engine->setProgramSource(1);
    }

    void cleanupTestCase() { engine.reset(); }

    void aShortRunMeasuresTheFormat()
    {
        QSignalSpy progress(engine.get(), &Engine::performanceTestProgress);
        QSignalSpy measured(engine.get(), &Engine::performanceTestMeasured);
        QSignalSpy finished(engine.get(), &Engine::performanceTestFinished);
        QSignalSpy errors(engine.get(), &Engine::errorOccurred);
        engine->startPerformanceTest(request({{1280, 720, 30.0}}));
        QVERIFY(finished.wait(FinishTimeoutMs));
        QCOMPARE(finished.first().first().toBool(), true);
        QCOMPARE(errors.size(), 0);
        QCOMPARE(measured.size(), 1);
        const auto measurement = measured.first().first().value<FormatMeasurement>();
        qInfo() << "720p30:" << measurement.frameCostMs << "ms por quadro," << measurement.cpuPercent << "% CPU,"
                << measurement.droppedFrames << "de" << measurement.frames << "perdidos";
        QCOMPARE(measurement.format.height, 720);
        QVERIFY(measurement.frames > 0);
        QVERIFY(measurement.frameCostMs >= 0.0);
        // Tempo de GPU de verdade (consultas GL_TIME_ELAPSED nos marcadores do canvas).
        QVERIFY(measurement.gpuMs > 0.0);
        QVERIFY(measurement.frameCostMs >= measurement.gpuMs);
        QVERIFY(measurement.encoded);
        QCOMPARE(measurement.measuredFps, 30.0);
        QVERIFY(progress.size() > 3);
        QCOMPARE(progress.last().at(2).toInt(), 0);
        QCOMPARE(activeVideoEncoders(), 0);
    }

    // ProRes não cabe em MP4: o arquivo do teste é .mov e o encoder fica ligado até o fim.
    void proResKeepsTheEncoderOn()
    {
        const FormatMeasurement measurement = runOne({1280, 720, 30.0}, RecordingTarget::Codec::ProRes);
        QVERIFY(measurement.isValid());
        QVERIFY(measurement.encoded);
        QCOMPARE(activeVideoEncoders(), 0);
    }

    void cancelStopsAndReleasesEverything()
    {
        const QSize program = programSize();
        QSignalSpy measured(engine.get(), &Engine::performanceTestMeasured);
        QSignalSpy finished(engine.get(), &Engine::performanceTestFinished);
        engine->startPerformanceTest(request({{1920, 1080, 30.0}, {1920, 1080, 60.0}}));
        QTest::qWait(1800); // depois da base, com o primeiro formato no ar
        engine->cancelPerformanceTest();
        QCOMPARE(finished.size(), 1);
        QCOMPARE(finished.first().first().toBool(), false);
        QCOMPARE(measured.size(), 0);
        QCOMPARE(activeVideoEncoders(), 0);
        QCOMPARE(programSize(), program); // o program não mudou
        engine->cancelPerformanceTest(); // de novo: nada
        QCOMPARE(finished.size(), 1);
    }

    void openingAPresetInAnotherFormatInterruptsTheTest()
    {
        QSignalSpy finished(engine.get(), &Engine::performanceTestFinished);
        QSignalSpy format(engine.get(), &Engine::videoFormatChanged);
        engine->startPerformanceTest(request({{1280, 720, 30.0}}));
        QTest::qWait(1800);
        // Outro preset com outro formato (obs_reset_video): o teste para antes.
        engine->loadProject(project({1280, 720, 30.0}));
        QCOMPARE(finished.size(), 1);
        QCOMPARE(finished.first().first().toBool(), false);
        QCOMPARE(format.size(), 0); // só avisa quando recusa: a troca valeu
        QCOMPARE(activeVideoEncoders(), 0);
    }

    // Regressão: refazer as cenas com o program sendo desenhado travava a libobs (o item com
    // textura era solto dentro da trava da cena e esperava o contexto gráfico, e a thread gráfica,
    // que segurava o contexto, esperava a trava da cena). Repete a troca para pegar o desenho.
    void reloadingWhileTheProgramRendersDoesNotHang()
    {
        for (int round = 0; round < ReloadRounds; ++round) {
            engine->loadProject(project({1280, 720, 30.0}));
            engine->setProgramSource(1);
            QTest::qWait(ReloadPauseMs);
        }
        QCOMPARE(programSize(), QSize(1280, 720));
    }
};

QTEST_MAIN(TestObsPerformance)
#include "tst_obsperformance.moc"
