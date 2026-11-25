#include "CapturedAudio.h"
#include "ObsEngine.h"

#include <QHash>
#include <QStandardPaths>
#include <QTest>

#include <memory>

using namespace fourclip;
using fourclip::test::CapturedRings;
using fourclip::test::CaptureSink;

// Medidores por input com a libobs de verdade (só no build com FOURCLIP_WITH_LIBOBS): um vídeo com
// som no program é medido depois do ganho da aba Áudio, continua medindo no mudo, volta a medir
// com a fonte refeita e cai para silêncio pausado; um título não tem som. Saídas de áudio falsas
// (nunca toca som). Pula se a libobs não iniciar.
class TestObsInputMeters : public QObject
{
    Q_OBJECT

private:
    static constexpr InputId VideoInput = 1;
    static constexpr InputId TitleInput = 2;
    static constexpr int SoundTimeoutMs = 4000;
    static constexpr int SilenceTimeoutMs = 1500;
    static constexpr double AudibleDb = -40.0;
    static constexpr double GainDropDb = -20.0;
    static constexpr double GainToleranceDb = 6.0;
    static constexpr int SettleMs = 600;

    CapturedRings rings;
    std::unique_ptr<ObsEngine> engine;
    QHash<InputId, InputAudioLevel> last; // o último nível de cada input
    int batches = 0;

    static Input videoWithSound()
    {
        Input input;
        input.id = VideoInput;
        input.name = QStringLiteral("Vídeo");
        input.kind = InputKind::Video;
        input.settings.insert(QStringLiteral("file"), QStringLiteral(FOURCLIP_TEST_FIXTURES "/azul-com-som.mp4"));
        input.settings.insert(QStringLiteral("loop"), true);
        return input;
    }

    static Input title()
    {
        Input input;
        input.id = TitleInput;
        input.name = QStringLiteral("Título");
        input.kind = InputKind::Title;
        return input;
    }

    double videoDb() const { return last.value(VideoInput).leftDb; }

    // Pico do vídeo depois de alguns lotes (o ganho e o mudo levam um instante para chegar).
    double settledVideoDb()
    {
        QTest::qWait(SettleMs);
        return videoDb();
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        ObsEngine::Options options;
        options.audioSinks = [this] { return std::make_unique<CaptureSink>(rings); };
        QString error;
        engine = ObsEngine::create(&error, options);
        if (!engine)
            QSKIP(qPrintable(QStringLiteral("libobs não iniciou: %1").arg(error)));
        connect(engine.get(), &Engine::inputAudioLevels, this, [this](const QList<InputAudioLevel> &levels) {
            ++batches;
            for (const InputAudioLevel &level : levels)
                last.insert(level.input, level);
        });
        Project project;
        project.name = QStringLiteral("Teste de medidores");
        project.inputs = {videoWithSound(), title()};
        project.program = VideoInput;
        engine->loadProject(project);
        engine->setProgramSource(VideoInput);
        engine->setMeteredInputs({VideoInput, TitleInput});
    }

    void cleanupTestCase() { engine.reset(); }

    void videoOnAirIsMeasured()
    {
        QTRY_VERIFY_WITH_TIMEOUT(last.value(VideoInput).hasAudio && videoDb() > AudibleDb, SoundTimeoutMs);
    }

    void silentInputReportsNoAudio()
    {
        QTRY_VERIFY_WITH_TIMEOUT(last.contains(TitleInput), SoundTimeoutMs);
        QVERIFY(!last.value(TitleInput).hasAudio);
        QCOMPARE(last.value(TitleInput).leftDb, AudioVolume::MinDb);
    }

    // O nível já vem com o ganho da aba Áudio (volume da fonte).
    void audioTabGainMovesTheMeter()
    {
        const double before = settledVideoDb();
        InputAudio quieter;
        quieter.gainDb = GainDropDb;
        engine->setInputAudio(VideoInput, quieter);
        const double after = settledVideoDb();
        qInfo() << "Pico antes:" << before << "dB | com -20 dB:" << after << "dB";
        QVERIFY2(qAbs((before - after) + GainDropDb) < GainToleranceDb, "o ganho da aba Áudio não chegou ao medidor");
        engine->setInputAudio(VideoInput, InputAudio{});
    }

    // Como os canais do mixer: o mudo esmaece na interface, mas o medidor continua medindo.
    void mutedInputStillMeasures()
    {
        engine->setInputMuted(VideoInput, true);
        QVERIFY2(settledVideoDb() > AudibleDb, "o input mudo parou de medir");
        engine->setInputMuted(VideoInput, false);
    }

    // updateInput refaz as fontes: o medidor passa para a fonte nova (referência fraca).
    void updateInputMeasuresTheNewSource()
    {
        engine->updateInput(videoWithSound());
        engine->setProgramSource(VideoInput);
        last.remove(VideoInput);
        QTRY_VERIFY_WITH_TIMEOUT(last.value(VideoInput).hasAudio && videoDb() > AudibleDb, SoundTimeoutMs);
    }

    // Pausado, a fonte não manda áudio e não chama o medidor: cai para silêncio pelo tempo.
    void pausedVideoFallsToSilence()
    {
        engine->mediaCommand(VideoInput, MediaCommand::PlayPause);
        QTRY_VERIFY_WITH_TIMEOUT(videoDb() <= AudioVolume::MinDb, SilenceTimeoutMs);
        engine->mediaCommand(VideoInput, MediaCommand::PlayPause);
        QTRY_VERIFY_WITH_TIMEOUT(videoDb() > AudibleDb, SoundTimeoutMs);
    }

    void removingAMeteredInputReportsNoAudio()
    {
        engine->removeInput(VideoInput);
        last.remove(VideoInput);
        QTRY_VERIFY_WITH_TIMEOUT(last.contains(VideoInput), SilenceTimeoutMs);
        QVERIFY(!last.value(VideoInput).hasAudio);
    }

    void emptyRequestStopsReports()
    {
        engine->setMeteredInputs({});
        QTest::qWait(SettleMs);
        const int stopped = batches;
        QTest::qWait(SettleMs);
        QCOMPARE(batches, stopped);
    }
};

QTEST_MAIN(TestObsInputMeters)
#include "tst_obsinputmeters.moc"
