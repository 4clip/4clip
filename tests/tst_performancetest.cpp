#include "ComputerImpact.h"
#include "FakeEngine.h"
#include "ImpactEstimate.h"
#include "InputModel.h"
#include "MemorySecretStore.h"
#include "OnAirWatch.h"
#include "OutputController.h"
#include "PerformanceRating.h"
#include "PerformanceResultModel.h"
#include "PerformanceTestController.h"
#include "RecordingController.h"
#include "ReplayController.h"
#include "StreamingController.h"
#include "VideoSettingsController.h"

#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace fourclip;
using namespace fourclip::test;

// Teste de desempenho (Configurações › Vídeo): faixas do veredito, estimativa do impacto,
// o controlador (recusa no ar, andamento, cancelamento, guardar neste computador) e o cartão de
// impacto. O motor é o FakeEngine: o teste emite os sinais que o motor emitiria.
class TestPerformanceTest : public QObject
{
    Q_OBJECT

private:
    const QDateTime when{QDate(2026, 11, 9), QTime(19, 42)};
    std::unique_ptr<QTemporaryDir> dir;
    std::unique_ptr<QSettings> settings;
    FakeEngine *engine = nullptr;
    MemorySecretStore secrets;
    StreamingController *streaming = nullptr;
    RecordingController *recording = nullptr;
    OutputController *output = nullptr;
    ReplayController *replay = nullptr;
    OnAirWatch *onAir = nullptr;
    InputModel *inputs = nullptr;
    VideoSettingsController *video = nullptr;
    PerformanceTestController *test = nullptr;

    static FormatMeasurement measurement(int width, int height, double fps, double frameCostMs, double cpu = 10.0)
    {
        FormatMeasurement result;
        result.format = {width, height, fps};
        result.frameCostMs = frameCostMs;
        result.cpuPercent = cpu;
        result.frames = 150;
        return result;
    }

    // As quatro medidas do teste, na ordem pedida: 720p30 16,5 %, 1080p30 37,5 %, 1080p60 75 %
    // e 4K30 96 % de carga.
    static QList<FormatMeasurement> fullRun()
    {
        return {measurement(1280, 720, 30, 5.5, 6), measurement(1920, 1080, 30, 12.5, 10),
                measurement(1920, 1080, 60, 12.5, 20), measurement(3840, 2160, 30, 32.0, 30)};
    }

    PerformanceTestController *makeController()
    {
        return new PerformanceTestController({engine, settings.get(), onAir, replay,
                                              [] { return OutputEncoding{RecordingTarget::Codec::Hevc, 9000, 192, AudioMixes::Master}; },
                                              [this] { return when; }},
                                             this);
    }

    void completeRun()
    {
        test->start();
        for (const FormatMeasurement &each : fullRun())
            emit engine->performanceTestMeasured(each);
        emit engine->performanceTestFinished(true);
    }

    static Input input(InputId id, InputKind::Value kind)
    {
        Input result;
        result.id = id;
        result.name = QStringLiteral("Input %1").arg(id);
        result.kind = kind;
        return result;
    }

private slots:
    void init()
    {
        dir = std::make_unique<QTemporaryDir>();
        settings = std::make_unique<QSettings>(dir->filePath(QStringLiteral("settings.ini")), QSettings::IniFormat);
        engine = new FakeEngine(this);
        streaming = new StreamingController(&secrets, keepChosenMix, this);
        recording = new RecordingController([] { return QStringLiteral("Evento"); }, {}, keepChosenMix, this);
        recording->update({{QStringLiteral("folder"), dir->path()}});
        output = new OutputController(engine, streaming, recording, this);
        replay = new ReplayController(engine, recording, this);
        onAir = new OnAirWatch(output, nullptr, this);
        inputs = new InputModel(this);
        video = new VideoSettingsController({engine, inputs, onAir}, this);
        test = makeController();
    }

    void cleanup()
    {
        delete test;
        delete video;
        delete inputs;
        delete onAir;
        delete replay;
        delete output;
        delete recording;
        delete streaming;
        delete engine;
        settings.reset();
        dir.reset();
    }

    // --- Faixas -------------------------------------------------------------------------------

    void loadIsTheShareOfTheFrameTime()
    {
        QCOMPARE(PerformanceRating::loadPercent(measurement(1920, 1080, 30, 10.0)), 30.0);
        QCOMPARE(PerformanceRating::loadPercent(measurement(1920, 1080, 60, 10.0)), 60.0);
    }

    void headroomBands_data()
    {
        QTest::addColumn<double>("frameCostMs");
        QTest::addColumn<QString>("key");
        // 30 fps: 33,3 ms por quadro.
        QTest::newRow("34,9 %") << 11.63 << QStringLiteral("plenty");
        QTest::newRow("35 %") << 11.67 << QStringLiteral("comfortable");
        QTest::newRow("59 %") << 19.7 << QStringLiteral("comfortable");
        QTest::newRow("60 %") << 20.0 << QStringLiteral("tight");
        QTest::newRow("84 %") << 28.0 << QStringLiteral("tight");
        QTest::newRow("85 %") << 28.34 << QStringLiteral("notRecommended");
        QTest::newRow("acima do quadro") << 50.0 << QStringLiteral("notRecommended");
    }

    void headroomBands()
    {
        QFETCH(double, frameCostMs);
        QFETCH(QString, key);
        QCOMPARE(PerformanceRating::key(PerformanceRating::rate(measurement(1920, 1080, 30, frameCostMs))), key);
    }

    void droppedFramesMakeTheVerdictWorse()
    {
        FormatMeasurement light = measurement(1280, 720, 30, 2.0);
        light.frames = 1000;
        light.droppedFrames = 5; // 0,5 %: ainda não
        QCOMPARE(PerformanceRating::rate(light), PerformanceRating::Headroom::Plenty);
        light.droppedFrames = 6;
        QCOMPARE(PerformanceRating::rate(light), PerformanceRating::Headroom::Tight);
        light.droppedFrames = 21;
        QCOMPARE(PerformanceRating::rate(light), PerformanceRating::Headroom::NotRecommended);
    }

    // Numa medida de ~150 quadros, um soluço de 1 ou 2 quadros não muda o veredito.
    void isolatedDroppedFramesDoNotCount()
    {
        FormatMeasurement light = measurement(1920, 1080, 30, 5.0); // frames = 150
        light.droppedFrames = 2;
        QCOMPARE(PerformanceRating::rate(light), PerformanceRating::Headroom::Plenty);
        light.droppedFrames = 3; // 2 %: no máximo "Aguenta, sem sobra"
        QCOMPARE(PerformanceRating::rate(light), PerformanceRating::Headroom::Tight);
    }

    void measurementSurvivesTheMapRoundTrip()
    {
        FormatMeasurement original = measurement(3840, 2160, 30, 31.5, 27.25);
        original.droppedFrames = 3;
        const FormatMeasurement back = FormatMeasurement::fromMap(original.toMap());
        QCOMPARE(back.format.height, 2160);
        QCOMPARE(back.frameCostMs, 31.5);
        QCOMPARE(back.cpuPercent, 27.25);
        QCOMPARE(back.droppedFrames, 3);
        QVERIFY(!FormatMeasurement::fromMap({{QStringLiteral("width"), 1920}}).isValid());
        QCOMPARE(FormatMeasurement::formatName({3840, 2160, 30.0}), QStringLiteral("4K 30"));
        QCOMPARE(FormatMeasurement::formatName({1920, 1080, 60.0}), QStringLiteral("1080p60"));
    }

    void measurementKeepsGpuRateAndEncoder()
    {
        FormatMeasurement original = measurement(1920, 1080, 60, 8.0);
        original.gpuMs = 1.25;
        original.measuredFps = 30.0;
        original.encoded = false;
        const FormatMeasurement back = FormatMeasurement::fromMap(original.toMap());
        QCOMPARE(back.gpuMs, 1.25);
        QCOMPARE(back.measuredFps, 30.0);
        QVERIFY(!back.encoded);
        QVERIFY(back.isExtrapolated());

        // Resultado guardado antes destes campos: GPU não medida, codificou, taxa desconhecida.
        QVariantMap old = original.toMap();
        old.remove(QStringLiteral("gpuMs"));
        old.remove(QStringLiteral("measuredFps"));
        old.remove(QStringLiteral("encoded"));
        const FormatMeasurement legacy = FormatMeasurement::fromMap(old);
        QCOMPARE(legacy.gpuMs, -1.0);
        QCOMPARE(legacy.gpuCostMs(), 8.0);
        QVERIFY(legacy.encoded);
        QVERIFY(!legacy.isExtrapolated());
    }

    // 1080p60 com o program em 30 (ou 29,97): custo por quadro medido, taxa estimada.
    void aRateAboveTheProgramIsEstimated()
    {
        FormatMeasurement sixty = measurement(1920, 1080, 60, 8.0);
        sixty.measuredFps = 29.97;
        QVERIFY(sixty.isExtrapolated());
        FormatMeasurement thirty = measurement(1920, 1080, 30, 8.0);
        thirty.measuredFps = 29.97;
        QVERIFY(!thirty.isExtrapolated());
        sixty.measuredFps = 60.0;
        QVERIFY(!sixty.isExtrapolated());

        PerformanceResultModel model;
        sixty.measuredFps = 30.0;
        sixty.encoded = false;
        model.setSamples({thirty, sixty});
        QCOMPARE(model.data(model.index(0), PerformanceResultModel::EstimatedRole).toBool(), false);
        QCOMPARE(model.data(model.index(1), PerformanceResultModel::EstimatedRole).toBool(), true);
        QCOMPARE(model.data(model.index(0), PerformanceResultModel::EncodedRole).toBool(), true);
        QCOMPARE(model.data(model.index(1), PerformanceResultModel::EncodedRole).toBool(), false);
    }

    // --- Estimativa --------------------------------------------------------------------------

    void estimateNeedsAMeasurement()
    {
        QVERIFY(!ImpactEstimate::estimate({}, {1920, 1080, 30.0}, {}));
        QVERIFY(!ImpactEstimate::estimate({measurement(0, 0, 0.0, 5.0)}, {1920, 1080, 30.0}, {})); // inválida
    }

    // Formatos fora dos testados (1440p, vertical, 576p) usam a medida de pixels mais próximos,
    // na proporção dos pixels: testar de novo não mudaria nada, então não pode ficar sem número.
    void estimateScalesTheClosestSizeForUntestedFormats()
    {
        const QList<FormatMeasurement> run = fullRun();
        QCOMPARE(ImpactEstimate::closest(run, {2560, 1440, 30.0})->format.height, 1080);
        const auto qhd = ImpactEstimate::estimate(run, {2560, 1440, 30.0}, {});
        QVERIFY(qhd);
        // 12,5 ms × (2560 × 1440) / (1920 × 1080) × 30 = 66,7 %.
        QVERIFY(qAbs(qhd->gpuPercent - 66.67) < 0.01);
        QVERIFY(qAbs(qhd->cpuPercent - 17.78) < 0.01);

        const auto vertical = ImpactEstimate::estimate(run, {1080, 1920, 60.0}, {});
        QVERIFY(vertical);
        QCOMPARE(ImpactEstimate::closest(run, {1080, 1920, 60.0})->format.fps, 60.0);
        QCOMPARE(vertical->gpuPercent, 75.0); // os mesmos pixels do 1080p60

        QCOMPARE(ImpactEstimate::closest(run, {720, 576, 25.0})->format.height, 720);
    }

    // O número "da GPU" é só o tempo de GPU medido; o custo do quadro (que inclui a thread de
    // vídeo) fica para o veredito.
    void estimateUsesTheGpuTimeWhenMeasured()
    {
        FormatMeasurement sample = measurement(1920, 1080, 30, 12.5);
        sample.gpuMs = 2.0;
        const auto impact = ImpactEstimate::estimate({sample}, {1920, 1080, 30.0}, {});
        QCOMPARE(impact->gpuPercent, 6.0);
        QCOMPARE(PerformanceRating::loadPercent(sample), 37.5);
    }

    void estimateUsesTheClosestRateAndTheProjectRate()
    {
        const QList<FormatMeasurement> run = fullRun();
        // 29,97 usa a amostra de 30: 12,5 ms × 29,97 = 37,5 %.
        const auto standard = ImpactEstimate::estimate(run, {1920, 1080, 29.97}, {});
        QVERIFY(standard);
        QVERIFY(qAbs(standard->gpuPercent - 37.46) < 0.01);
        QVERIFY(qAbs(standard->cpuPercent - 9.99) < 0.01);
        QCOMPARE(standard->level, ImpactEstimate::Level::Comfortable);
        // 50 usa a de 60: 12,5 ms × 50 = 62,5 %; CPU 20 × 50/60.
        const auto pal = ImpactEstimate::estimate(run, {1920, 1080, 50.0}, {});
        QCOMPARE(pal->gpuPercent, 62.5);
        QVERIFY(qAbs(pal->cpuPercent - 16.67) < 0.01);
        QCOMPARE(pal->level, ImpactEstimate::Level::Moderate);
    }

    void projectWeightGrowsWithWhatTheProjectHas()
    {
        QCOMPARE(ImpactEstimate::projectWeight({}), 1.0);
        QCOMPARE(ImpactEstimate::projectWeight({6, 0, 0, 0}), 1.0); // o tamanho da cena de teste
        // 10 inputs (4 além), 3 câmeras, 1 destino, 2 ISOs.
        QVERIFY(qAbs(ImpactEstimate::projectWeight({10, 3, 1, 2}) - (1.0 + 0.12 + 0.15 + 0.15 + 0.7)) < 1e-9);
        const auto heavy = ImpactEstimate::estimate(fullRun(), {3840, 2160, 30.0}, {10, 3, 1, 2});
        QCOMPARE(heavy->gpuPercent, 100.0); // limitado
        QCOMPARE(heavy->level, ImpactEstimate::Level::Limit);
    }

    // --- Controlador -------------------------------------------------------------------------

    void startAsksTheEngineForTheFourFormatsWithTheRecordingEncoder()
    {
        QSignalSpy running(test, &PerformanceTestController::runningChanged);
        test->start();
        QVERIFY(test->running());
        QCOMPARE(running.size(), 1);
        QCOMPARE(engine->performanceTests.size(), 1);
        const PerformanceTestRequest &request = engine->performanceTests.first();
        QCOMPARE(request.formats.size(), 4);
        QCOMPARE(request.formats.at(2).fps, 60.0);
        QCOMPARE(request.formats.at(3).height, 2160);
        QCOMPARE(request.secondsPerFormat, PerformanceTestController::SecondsPerFormat);
        QCOMPARE(request.encoding.codec, RecordingTarget::Codec::Hevc);
        QCOMPARE(request.encoding.videoKbps, 9000);
        QCOMPARE(test->currentFormat(), QStringLiteral("720p30"));
        QCOMPARE(test->secondsLeft(), 28);

        test->start(); // um de cada vez
        QCOMPARE(engine->performanceTests.size(), 1);
    }

    void refusesWithSomethingOnAir()
    {
        QSignalSpy blocker(test, &PerformanceTestController::blockerChanged);
        output->setFullscreenOutput(true);
        QCOMPARE(test->blocker(), QStringLiteral("onAir"));
        QCOMPARE(blocker.size(), 1);
        test->start();
        QVERIFY(!test->running());
        QVERIFY(engine->performanceTests.isEmpty());

        output->setFullscreenOutput(false);
        QCOMPARE(test->blocker(), QString());
        QCOMPARE(blocker.size(), 2);
    }

    void refusesWithTheReplayOn()
    {
        recording->update({{QStringLiteral("replayEnabled"), true}});
        QVERIFY(replay->active());
        QCOMPARE(test->blocker(), QStringLiteral("replay"));
        test->start();
        QVERIFY(engine->performanceTests.isEmpty());
    }

    void goingOnAirInTheMiddleCancels()
    {
        test->start();
        output->toggleRecording();
        QVERIFY(onAir->onAir());
        QCOMPARE(engine->performanceCancels, 1);
        QVERIFY(!test->running());
    }

    void turningTheReplayOnInTheMiddleCancels()
    {
        test->start();
        QSignalSpy blocker(test, &PerformanceTestController::blockerChanged);
        recording->update({{QStringLiteral("replayEnabled"), true}});
        QVERIFY(replay->active());
        QCOMPARE(engine->performanceCancels, 1);
        QVERIFY(!test->running());
        QCOMPARE(test->blocker(), QStringLiteral("replay"));
        QCOMPARE(blocker.size(), 1);
    }

    void progressFollowsTheEngine()
    {
        test->start();
        QSignalSpy progress(test, &PerformanceTestController::progressChanged);
        emit engine->performanceTestProgress(2, 0.4, 12);
        QCOMPARE(test->currentFormat(), QStringLiteral("1080p60"));
        QCOMPARE(test->secondsLeft(), 12);
        QCOMPARE(test->progress(), 0.4);
        QCOMPARE(progress.size(), 1);
        emit engine->performanceTestProgress(2, 0.4, 12); // igual: sem aviso
        QCOMPARE(progress.size(), 1);
        emit engine->performanceTestProgress(9, 0.5, 10); // índice fora do pedido: ignorado
        QCOMPARE(test->currentFormat(), QStringLiteral("1080p60"));
    }

    void aCompleteRunBecomesTheResultWithDateAndIsSaved()
    {
        QVERIFY(!test->hasResults());
        QSignalSpy results(test, &PerformanceTestController::resultsChanged);
        completeRun();
        QVERIFY(!test->running());
        QCOMPARE(results.size(), 1);
        QCOMPARE(test->testedAt(), when);
        PerformanceResultModel *model = test->results();
        QCOMPARE(model->rowCount(), 4);
        const auto headroom = [model](int row) {
            return model->data(model->index(row), PerformanceResultModel::HeadroomRole).toString();
        };
        QCOMPARE(model->data(model->index(3), PerformanceResultModel::LabelRole).toString(), QStringLiteral("4K 30"));
        QCOMPARE(headroom(0), QStringLiteral("plenty"));
        QCOMPARE(headroom(1), QStringLiteral("comfortable"));
        QCOMPARE(headroom(2), QStringLiteral("tight"));
        QCOMPARE(headroom(3), QStringLiteral("notRecommended"));

        // Outro controlador (o 4clip aberto de novo) lê o último teste deste computador.
        std::unique_ptr<PerformanceTestController> reopened(makeController());
        QCOMPARE(reopened->testedAt(), when);
        QCOMPARE(reopened->samples().size(), 4);
        QCOMPARE(reopened->samples().at(2).frameCostMs, 12.5);
    }

    void cancelStopsTheEngineAndKeepsThePreviousResult()
    {
        completeRun();
        test->start();
        emit engine->performanceTestMeasured(measurement(1280, 720, 30, 30.0));
        QSignalSpy results(test, &PerformanceTestController::resultsChanged);
        test->cancel();
        QCOMPARE(engine->performanceCancels, 1);
        QVERIFY(!test->running());
        QCOMPARE(test->secondsLeft(), 0);
        QCOMPARE(results.size(), 0);
        QCOMPARE(test->samples().first().frameCostMs, 5.5);
    }

    void lateSignalsAfterACancelAreIgnored()
    {
        engine->answerPerformanceCancel = false; // o motor confirma depois
        test->start();
        test->cancel();
        QVERIFY(!test->running());
        for (const FormatMeasurement &each : fullRun())
            emit engine->performanceTestMeasured(each);
        emit engine->performanceTestFinished(true);
        QVERIFY(!test->hasResults());
    }

    void anInterruptedOrIncompleteRunSavesNothing()
    {
        test->start();
        emit engine->performanceTestMeasured(fullRun().first());
        emit engine->performanceTestFinished(false); // falha no motor
        QVERIFY(!test->running());
        QVERIFY(!test->hasResults());

        test->start();
        emit engine->performanceTestMeasured(fullRun().first());
        emit engine->performanceTestFinished(true); // faltam formatos
        QVERIFY(!test->hasResults());
        QVERIFY(!settings->contains(QStringLiteral("performanceTest/samples")));
    }

    void cancelWithoutATestDoesNothing()
    {
        test->cancel();
        QCOMPARE(engine->performanceCancels, 0);
    }

    // --- Cartão de impacto -------------------------------------------------------------------

    void impactWithoutATestHasNoNumbers()
    {
        ComputerImpact impact({test, video, inputs, streaming, recording});
        QVERIFY(!impact.hasEstimate());
        QCOMPARE(impact.level(), QString());
        QCOMPARE(impact.diskGigabytesPerHour(), recording->totalGigabytesPerHour());
    }

    void impactFollowsTheTestTheFormatAndTheProject()
    {
        ComputerImpact impact({test, video, inputs, streaming, recording});
        QSignalSpy changed(&impact, &ComputerImpact::changed);
        completeRun();
        QVERIFY(impact.hasEstimate());
        QCOMPARE(impact.gpuPercent(), 38); // 1080p30 do projeto padrão: 37,5 %
        QCOMPARE(impact.level(), QStringLiteral("comfortable"));
        QCOMPARE(changed.size(), 1);

        video->setFrameRate(60.0);
        QCOMPARE(impact.gpuPercent(), 75);
        QCOMPARE(impact.cpuPercent(), 20);
        QCOMPARE(impact.level(), QStringLiteral("limit"));

        inputs->setInputs({input(1, InputKind::Camera), input(2, InputKind::Camera), input(3, InputKind::Camera),
                           input(4, InputKind::Image)});
        QCOMPARE(impact.inputCount(), 4);
        QCOMPARE(impact.cameraCount(), 3);
        QCOMPARE(impact.gpuPercent(), 86); // 75 % × (1 + 3 × 0,05)

        MultiCorderSettings iso;
        iso.isoInputs = {1, 2};
        recording->setMultiCorder(iso);
        QCOMPARE(impact.isoCount(), 2);
        QCOMPARE(impact.diskGigabytesPerHour(), recording->totalGigabytesPerHour());

        const int before = int(changed.size());
        video->setFrameRate(60.0); // nada mudou: sem aviso
        QCOMPARE(changed.size(), before);
    }

    // O WAV de um input só de áudio não renderiza nem codifica vídeo: fora da conta da GPU, mas
    // dentro da do disco. Trocar o arquivo do input para um vídeo volta a pesar.
    void audioOnlyIsoDoesNotWeighOnTheGpu()
    {
        Input sound = input(3, InputKind::Video);
        sound.settings.insert(QStringLiteral("file"), QStringLiteral("/m/som.wav"));
        inputs->setInputs({input(1, InputKind::Camera), input(2, InputKind::Camera), sound});
        recording->setAudioOnlyInputs({3}); // o MultiCorderController faz isso no app
        MultiCorderSettings iso;
        iso.isoInputs = {1, 3};
        recording->setMultiCorder(iso);
        ComputerImpact impact({test, video, inputs, streaming, recording});
        QCOMPARE(impact.isoCount(), 1);
        QCOMPARE(impact.diskGigabytesPerHour(), recording->totalGigabytesPerHour());
        QCOMPARE(recording->totalGigabytesPerHour(), recording->gigabytesPerHour() + recording->isoGigabytesPerInput()
                                                         + RecordingSettings::wavGigabytesPerHour());

        QSignalSpy changed(&impact, &ComputerImpact::changed);
        sound.settings.insert(QStringLiteral("file"), QStringLiteral("/m/abertura.mp4"));
        inputs->replace(sound);
        QCOMPARE(impact.isoCount(), 2);
        QVERIFY(changed.size() >= 1);
    }
};

QTEST_GUILESS_MAIN(TestPerformanceTest)
#include "tst_performancetest.moc"
