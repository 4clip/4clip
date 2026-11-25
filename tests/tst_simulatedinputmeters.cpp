#include "SimulatedInputMeters.h"

#include <QTest>

using namespace fourclip;

namespace {

constexpr InputId Camera = 1;
constexpr InputId Title = 2;
constexpr InputId Unknown = 9;

Input makeInput(InputId id, InputKind::Value kind)
{
    Input input;
    input.id = id;
    input.kind = kind;
    return input;
}

const InputAudioLevel *find(const QList<InputAudioLevel> &levels, InputId input)
{
    for (const InputAudioLevel &level : levels) {
        if (level.input == input)
            return &level;
    }
    return nullptr;
}

} // namespace

// Medidores por input do motor simulado: nível plausível para quem pode ter som, silêncio sem
// som para os outros, nada para quem não foi pedido ou o motor não conhece.
class TestSimulatedInputMeters : public QObject
{
    Q_OBJECT

private:
    SimulatedInputMeters meters;

private slots:
    void init()
    {
        meters = SimulatedInputMeters();
        meters.track(makeInput(Camera, InputKind::Camera));
        meters.track(makeInput(Title, InputKind::Title));
    }

    void requestedInputsWithSoundGetLevels()
    {
        meters.setInputs({Camera});
        const QList<InputAudioLevel> levels = meters.tick();
        QCOMPARE(levels.size(), 1);
        QCOMPARE(levels.first().input, Camera);
        QVERIFY(levels.first().hasAudio);
        QVERIFY(levels.first().leftDb > AudioVolume::MinDb);
        QVERIFY(levels.first().leftDb <= 0.0);
    }

    void silentKindsReportNoAudio()
    {
        meters.setInputs({Camera, Title});
        const QList<InputAudioLevel> levels = meters.tick();
        const InputAudioLevel *title = find(levels, Title);
        QVERIFY(title);
        QVERIFY(!title->hasAudio);
        QCOMPARE(title->leftDb, AudioVolume::MinDb);
        QCOMPARE(title->rightDb, AudioVolume::MinDb);
    }

    void unknownInputIsNotReported()
    {
        meters.setInputs({Camera, Unknown});
        QVERIFY(!find(meters.tick(), Unknown));
    }

    void forgottenInputIsNotReported()
    {
        meters.setInputs({Camera, Title});
        meters.forget(Camera);
        const QList<InputAudioLevel> levels = meters.tick();
        QVERIFY(!find(levels, Camera));
        QVERIFY(find(levels, Title));
    }

    void emptyRequestStopsReports()
    {
        meters.setInputs({Camera});
        QVERIFY(!meters.isEmpty());
        meters.setInputs({});
        QVERIFY(meters.isEmpty());
        QVERIFY(meters.tick().isEmpty());
    }

    void clearForgetsEveryInput()
    {
        meters.setInputs({Camera, Title});
        meters.clear();
        QVERIFY(meters.tick().isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestSimulatedInputMeters)
#include "tst_simulatedinputmeters.moc"
