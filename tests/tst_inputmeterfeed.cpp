#include "FakeEngine.h"
#include "InputMeterFeed.h"
#include "InputModel.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

namespace {

constexpr InputId Pulpit = 1;
constexpr InputId Choir = 2;
constexpr InputId Video = 3;
constexpr InputId Missing = 9;

QList<Input> makeInputs()
{
    QList<Input> list;
    for (InputId id : {Pulpit, Choir, Video}) {
        Input input;
        input.id = id;
        input.name = QStringLiteral("Input %1").arg(id);
        list.append(input);
    }
    return list;
}

InputAudioLevel levelOf(InputId input, double db)
{
    InputAudioLevel level;
    level.input = input;
    level.leftDb = db;
    level.rightDb = db - 1.0;
    level.hasAudio = true;
    return level;
}

} // namespace

// Pedidos de vários consumidores viram um só pedido ao motor; os níveis chegam a quem pediu.
class TestInputMeterFeed : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    InputMeterFeed *feed = nullptr;
    QObject *first = nullptr;
    QObject *second = nullptr;

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        inputs->setInputs(makeInputs());
        feed = new InputMeterFeed(engine, inputs, this);
        first = new QObject(this);
        second = new QObject(this);
    }

    void cleanup()
    {
        delete first;
        delete second;
        delete feed;
        delete inputs;
        delete engine;
    }

    void requestsReachEngineAsSortedUnion()
    {
        feed->request(first, {Video, Pulpit});
        feed->request(second, {Pulpit, Choir});
        QCOMPARE(engine->meteredInputs.last(), (QList<InputId>{Pulpit, Choir, Video}));
    }

    void sameRequestIsNotResent()
    {
        feed->request(first, {Pulpit, Choir});
        const qsizetype calls = engine->meteredInputs.size();
        feed->request(first, {Choir, Pulpit});
        feed->request(second, {Pulpit});
        QCOMPARE(engine->meteredInputs.size(), calls);
    }

    void emptyRequestWithdraws()
    {
        feed->request(first, {Pulpit});
        feed->request(first, {});
        QCOMPARE(engine->meteredInputs.last(), QList<InputId>{});
    }

    void destroyedConsumerWithdraws()
    {
        feed->request(first, {Pulpit});
        feed->request(second, {Choir});
        delete first;
        first = nullptr;
        QCOMPARE(engine->meteredInputs.last(), QList<InputId>{Choir});
    }

    void unknownIdsAreNotRequested()
    {
        feed->request(first, {Missing, Pulpit});
        QCOMPARE(engine->meteredInputs.last(), QList<InputId>{Pulpit});
    }

    void levelsOfUnrequestedInputsAreIgnored()
    {
        feed->request(first, {Pulpit});
        QSignalSpy changed(feed, &InputMeterFeed::levelsChanged);
        emit engine->inputAudioLevels({levelOf(Choir, -10.0)});
        QCOMPARE(changed.count(), 0);
        QVERIFY(!feed->level(Choir).hasAudio);
        QCOMPARE(feed->level(Choir).leftDb, AudioVolume::MinDb);
    }

    void repeatedLevelDoesNotNotify()
    {
        feed->request(first, {Pulpit});
        emit engine->inputAudioLevels({levelOf(Pulpit, -12.0)});
        QSignalSpy changed(feed, &InputMeterFeed::levelsChanged);
        emit engine->inputAudioLevels({levelOf(Pulpit, -12.0)});
        emit engine->inputAudioLevels({levelOf(Pulpit, -12.18)}); // mesmo degrau de 0,5 dB
        QCOMPARE(changed.count(), 0);
        QCOMPARE(feed->level(Pulpit).leftDb, -12.0);
        emit engine->inputAudioLevels({levelOf(Pulpit, -6.0)});
        QCOMPARE(changed.count(), 1);
        QCOMPARE(feed->level(Pulpit).leftDb, -6.0);
    }

    void levelReachesConsumersOncePerBatch()
    {
        feed->request(first, {Pulpit, Choir});
        QSignalSpy changed(feed, &InputMeterFeed::levelsChanged);
        emit engine->inputAudioLevels({levelOf(Pulpit, -12.0), levelOf(Choir, -20.0)});
        QCOMPARE(changed.count(), 1);
        QCOMPARE(feed->level(Pulpit).leftDb, -12.0);
        QCOMPARE(feed->level(Pulpit).rightDb, -13.0);
        QVERIFY(feed->level(Pulpit).hasAudio);
        QCOMPARE(feed->level(Choir).leftDb, -20.0);
    }

    void unmeasuredInputIsSilentWithoutAudio()
    {
        feed->request(first, {Pulpit});
        const InputAudioLevel level = feed->level(Pulpit);
        QCOMPARE(level.input, Pulpit);
        QCOMPARE(level.leftDb, AudioVolume::MinDb);
        QCOMPARE(level.rightDb, AudioVolume::MinDb);
        QVERIFY(!level.hasAudio);
    }

    void withdrawnInputForgetsItsLevel()
    {
        feed->request(first, {Pulpit});
        emit engine->inputAudioLevels({levelOf(Pulpit, -12.0)});
        feed->request(first, {});
        QVERIFY(!feed->level(Pulpit).hasAudio);
    }

    void removedInputIsForgottenAndResent()
    {
        feed->request(first, {Pulpit, Choir});
        emit engine->inputAudioLevels({levelOf(Choir, -12.0)});
        QVERIFY(inputs->remove(Choir));
        QVERIFY(!feed->level(Choir).hasAudio);
        QCOMPARE(engine->meteredInputs.last(), QList<InputId>{Pulpit});
    }

    void projectReloadClearsLevels()
    {
        feed->request(first, {Pulpit});
        emit engine->inputAudioLevels({levelOf(Pulpit, -12.0)});
        inputs->setInputs(makeInputs());
        QVERIFY(!feed->level(Pulpit).hasAudio);
    }

    void requestWithoutConsumerIsIgnored()
    {
        const qsizetype calls = engine->meteredInputs.size();
        feed->request(nullptr, {Pulpit});
        QCOMPARE(engine->meteredInputs.size(), calls);
    }
};

QTEST_GUILESS_MAIN(TestInputMeterFeed)
#include "tst_inputmeterfeed.moc"
