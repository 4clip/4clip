#include "AudioModel.h"
#include "FakeEngine.h"
#include "InputMeterFeed.h"
#include "InputModel.h"
#include "MultiviewController.h"
#include "MultiviewMeters.h"
#include "MultiviewModel.h"
#include "SwitcherController.h"

#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

namespace {

constexpr InputId Pulpit = 1;
constexpr InputId Choir = 2;
constexpr InputId Video = 3;

// Quadros do 3x3 padrão: preview, program e os três inputs; o resto vazio.
constexpr int PreviewCell = 0;
constexpr int ProgramCell = 1;
constexpr int PulpitCell = 2;
constexpr int VideoCell = 4;
constexpr int EmptyCell = 8;

QList<Input> makeInputs()
{
    QList<Input> list;
    for (InputId id : {Pulpit, Choir, Video}) {
        Input input;
        input.id = id;
        input.name = QStringLiteral("Input %1").arg(id);
        input.kind = id == Video ? InputKind::Video : InputKind::Camera;
        list.append(input);
    }
    return list;
}

QList<AudioChannel> makeChannels()
{
    AudioChannel mic;
    mic.name = QStringLiteral("Microfone");
    mic.device = QStringLiteral("default");
    AudioChannel master;
    master.name = QStringLiteral("Master");
    master.master = true;
    return {mic, master};
}

InputAudioLevel levelOf(InputId input, double db)
{
    InputAudioLevel level;
    level.input = input;
    level.leftDb = db;
    level.rightDb = db;
    level.hasAudio = true;
    return level;
}

} // namespace

// Medidores dos quadros do multiview: o que é pedido ao motor e o nível que cada quadro mostra.
class TestMultiviewMeters : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;
    MultiviewController *multiview = nullptr;
    InputMeterFeed *feed = nullptr;
    AudioModel *audio = nullptr;
    MultiviewMeters *meters = nullptr;

    double level(int cell) const
    {
        return multiview->cells()->data(multiview->cells()->index(cell), MultiviewModel::LevelLeftRole).toDouble();
    }

    QList<InputId> requested() const
    {
        return engine->meteredInputs.isEmpty() ? QList<InputId>{} : engine->meteredInputs.last();
    }

    void turnOn() { multiview->setOption(QStringLiteral("meters"), true); }

    // Só o preview e o program ficam nos quadros.
    void keepOnlyPreviewAndProgram()
    {
        for (int cell = PulpitCell; cell <= VideoCell; ++cell)
            multiview->setCellSource(cell, OutputSource::none().key());
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        inputs->setInputs(makeInputs());
        switcher = new SwitcherController(engine, inputs, new TransitionsController(this), this);
        switcher->reset(Pulpit, Choir);
        multiview = new MultiviewController(inputs, switcher, this);
        feed = new InputMeterFeed(engine, inputs, this);
        audio = new AudioModel(this);
        audio->setChannels(makeChannels());
        meters = new MultiviewMeters({multiview, switcher, feed, audio}, this);
    }

    void cleanup()
    {
        delete meters;
        delete audio;
        delete feed;
        delete multiview;
        delete switcher;
        delete inputs;
        delete engine;
    }

    void nothingRequestedWhileOptionOff()
    {
        QVERIFY(requested().isEmpty());
        emit engine->inputAudioLevels({levelOf(Pulpit, -10.0)});
        QCOMPARE(level(PulpitCell), AudioVolume::MinDb);
    }

    void turningOnRequestsCellInputs()
    {
        turnOn();
        QCOMPARE(requested(), (QList<InputId>{Pulpit, Choir, Video}));
    }

    void turningOnRequestsPreviewAndProgramInputs()
    {
        keepOnlyPreviewAndProgram();
        turnOn();
        QCOMPARE(requested(), (QList<InputId>{Pulpit, Choir}));
    }

    void previewChangeUpdatesRequest()
    {
        keepOnlyPreviewAndProgram();
        turnOn();
        switcher->selectPreview(Video);
        QCOMPARE(requested(), (QList<InputId>{Pulpit, Video}));
    }

    void layoutChangeUpdatesRequest()
    {
        turnOn();
        multiview->setLayout(QStringLiteral("2x2")); // preview, program, Púlpito e Coral
        QCOMPARE(requested(), (QList<InputId>{Pulpit, Choir}));
    }

    void silentInputIsNotRequested()
    {
        Input video = *inputs->find(Video);
        video.kind = InputKind::Title;
        QVERIFY(inputs->replace(video));
        turnOn();
        QCOMPARE(requested(), (QList<InputId>{Pulpit, Choir}));
    }

    void turningOffWithdraws()
    {
        turnOn();
        multiview->setOption(QStringLiteral("meters"), false);
        QVERIFY(requested().isEmpty());
    }

    void inputCellShowsItsInputLevel()
    {
        turnOn();
        emit engine->inputAudioLevels({levelOf(Video, -15.0)});
        QCOMPARE(level(VideoCell), -15.0);
    }

    void previewCellFollowsThePreviewInput()
    {
        turnOn();
        emit engine->inputAudioLevels({levelOf(Choir, -18.0)});
        QCOMPARE(level(PreviewCell), -18.0);

        switcher->selectPreview(Video);
        emit engine->inputAudioLevels({levelOf(Video, -9.0)});
        QCOMPARE(level(PreviewCell), -9.0);
    }

    // O Master ainda não leva o som dos inputs: o PGM mostra o mais alto dos dois.
    void programCellShowsLouderOfMasterAndProgramInput()
    {
        turnOn();
        audio->setLevels(audio->masterRow(), -30.0, -30.0);
        emit engine->inputAudioLevels({levelOf(Pulpit, -20.0)});
        QCOMPARE(level(ProgramCell), -20.0);

        audio->setLevels(audio->masterRow(), -5.0, -5.0);
        QCOMPARE(level(ProgramCell), -5.0);
    }

    void masterLevelUpdatesProgramCell()
    {
        turnOn();
        audio->setLevels(audio->masterRow(), -8.0, -9.0);
        const QModelIndex program = multiview->cells()->index(ProgramCell);
        QCOMPARE(multiview->cells()->data(program, MultiviewModel::LevelLeftRole).toDouble(), -8.0);
        QCOMPARE(multiview->cells()->data(program, MultiviewModel::LevelRightRole).toDouble(), -9.0);
    }

    void emptyCellStaysSilent()
    {
        turnOn();
        emit engine->inputAudioLevels({levelOf(Pulpit, -10.0), levelOf(Choir, -10.0), levelOf(Video, -10.0)});
        QCOMPARE(level(EmptyCell), AudioVolume::MinDb);
    }

    void turningOffSilencesTheCells()
    {
        turnOn();
        emit engine->inputAudioLevels({levelOf(Video, -12.0)});
        multiview->setOption(QStringLiteral("meters"), false);
        QCOMPARE(level(VideoCell), AudioVolume::MinDb);
    }
};

QTEST_GUILESS_MAIN(TestMultiviewMeters)
#include "tst_multiviewmeters.moc"
