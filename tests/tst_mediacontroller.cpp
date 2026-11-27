#include "FakeEngine.h"
#include "InputModel.h"
#include "MediaController.h"
#include "MediaTime.h"
#include "PluginActions.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

namespace {

// As ações de plugin que a barra roda (‹ › do Hinário): só guarda os passos.
class StepRecorder final : public PluginActions
{
public:
    QList<Info> actionList() const override { return {}; }
    QString actionLabel(const QString &) const override { return {}; }
    bool runAction(const QString &, InputId) override { return false; }
    bool step(InputId input, int delta) override
    {
        steps.append({input, delta});
        return true;
    }
    bool first(InputId input) override
    {
        firsts.append(input);
        return true;
    }

    QList<QPair<InputId, int>> steps;
    QList<InputId> firsts;
};

} // namespace

class TestMediaController : public QObject
{
    Q_OBJECT

private:
    static constexpr InputId CameraId = 1;
    static constexpr InputId VideoId = 2;
    static constexpr InputId ListId = 3;
    static constexpr InputId SlidesId = 4;
    static constexpr InputId PluginId = 5;

    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    MediaController *media = nullptr;

    static Input make(InputId id, InputKind::Value kind, QVariantMap settings = {})
    {
        Input input;
        input.id = id;
        input.kind = kind;
        input.name = QStringLiteral("Input %1").arg(id);
        input.settings = std::move(settings);
        return input;
    }

    void playing(InputId id, int positionMs, int durationMs)
    {
        inputs->setMediaStatus(id, positionMs, durationMs, int(MediaState::Playing));
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        inputs->setInputs({make(CameraId, InputKind::Camera),
                           make(VideoId, InputKind::Video, {{QStringLiteral("loop"), true}}),
                           make(ListId, InputKind::List), make(SlidesId, InputKind::Slides),
                           make(PluginId, InputKind::Plugin)});
        media = new MediaController(engine, inputs, this);
    }

    void cleanup()
    {
        delete media;
        delete inputs;
        delete engine;
    }

    // Hinário sob o preview/program: com a posição informada pelo plugin, a barra mostra
    // ‹ 3 / 17 › e as setas rodam as ações do plugin; sem posição, não há barra.
    void pluginWithPositionStepsThroughItsActions()
    {
        StepRecorder plugins;
        media->setPluginActions(&plugins);
        QVERIFY(media->status(PluginId).isEmpty());
        media->next(PluginId);
        QVERIFY(plugins.steps.isEmpty());

        inputs->setSequencePosition(PluginId, 2, 17);
        const QVariantMap status = media->status(PluginId);
        QVERIFY(status.value(QStringLiteral("pluginSteps")).toBool());
        QVERIFY(!status.value(QStringLiteral("timeline")).toBool());
        QCOMPARE(status.value(QStringLiteral("itemNumber")).toInt(), 3);
        QCOMPARE(status.value(QStringLiteral("itemCount")).toInt(), 17);
        media->next(PluginId);
        media->previous(PluginId);
        QCOMPARE(plugins.steps, (QList<QPair<InputId, int>>{{PluginId, +1}, {PluginId, -1}}));
        QVERIFY(engine->sequenceSteps.isEmpty());
        media->setPluginActions(nullptr);
    }

    void ignoresUnknownIdsAndInputsWithoutMedia()
    {
        for (int id : {CameraId, 99, int(NoInput)}) {
            media->playPause(id);
            media->restart(id);
            media->seek(id, 1000);
            media->next(id);
            media->previous(id);
            media->first(id);
            QVERIFY(media->status(id).isEmpty());
        }
        QVERIFY(engine->mediaCommands.isEmpty());
        QVERIFY(engine->seeks.isEmpty());
        QVERIFY(engine->sequenceSteps.isEmpty());
    }

    void playPauseAndRestartGoToTheEngine()
    {
        media->playPause(VideoId);
        media->restart(ListId);
        QCOMPARE(engine->mediaCommands.size(), 2);
        QCOMPARE(engine->mediaCommands.at(0), qMakePair(VideoId, MediaCommand::PlayPause));
        QCOMPARE(engine->mediaCommands.at(1), qMakePair(ListId, MediaCommand::Restart));
    }

    void slidesHaveNoPlayback()
    {
        media->playPause(SlidesId);
        media->restart(SlidesId);
        media->seek(SlidesId, 10);
        QVERIFY(engine->mediaCommands.isEmpty());
        QVERIFY(engine->seeks.isEmpty());
    }

    void seekIsClampedToDuration()
    {
        playing(VideoId, 1000, 40000);
        media->seek(VideoId, -500);
        media->seek(VideoId, 12000);
        media->seek(VideoId, 90000);
        const QList<QPair<InputId, int>> expected{{VideoId, 0}, {VideoId, 12000}, {VideoId, 40000}};
        QCOMPARE(engine->seeks, expected);
    }

    void seekWithoutKnownDurationIsIgnored()
    {
        media->seek(VideoId, 1000);
        QVERIFY(engine->seeks.isEmpty());
    }

    void nextStepsSequencesAndJumpsVideoToTheEnd()
    {
        playing(VideoId, 5000, 30000);
        media->next(ListId);
        media->next(SlidesId);
        media->next(VideoId);
        const QList<QPair<InputId, int>> steps{{ListId, +1}, {SlidesId, +1}};
        QCOMPARE(engine->sequenceSteps, steps);
        QCOMPARE(engine->seeks, (QList<QPair<InputId, int>>{{VideoId, 30000}}));
    }

    void previousRestartsVideo()
    {
        media->previous(VideoId);
        QCOMPARE(engine->mediaCommands, (QList<QPair<InputId, MediaCommand>>{{VideoId, MediaCommand::Restart}}));
        QVERIFY(engine->sequenceSteps.isEmpty());
    }

    void previousOnListRestartsItemAfterThreshold()
    {
        playing(ListId, MediaController::RestartThresholdMs + 1, 60000);
        media->previous(ListId);
        QCOMPARE(engine->mediaCommands, (QList<QPair<InputId, MediaCommand>>{{ListId, MediaCommand::Restart}}));

        playing(ListId, 1000, 60000);
        media->previous(ListId);
        QCOMPARE(engine->sequenceSteps, (QList<QPair<InputId, int>>{{ListId, -1}}));
    }

    // Numa imagem da lista o motor avisa "sem mídia" (antes deixava o tempo do vídeo
    // anterior): a barra some e ⏮ volta um item em vez de recomeçar o vídeo escondido.
    void listOnAnImageItemHasNoTimelineAndStepsBack()
    {
        playing(ListId, 20000, 30000);
        inputs->setMediaStatus(ListId, 0, 0, int(MediaState::None)); // passou para a imagem

        QVERIFY(!media->status(ListId).value(QStringLiteral("seekable")).toBool());
        media->previous(ListId);
        QVERIFY(engine->mediaCommands.isEmpty());
        QCOMPARE(engine->sequenceSteps, (QList<QPair<InputId, int>>{{ListId, -1}}));
    }

    // Reiniciar: Slides e Lista voltam ao primeiro item de uma vez (a posição vem do motor);
    // já no primeiro, os Slides não fazem nada e a Lista recomeça o item.
    void firstGoesBackToTheFirstItem()
    {
        inputs->setSequencePosition(SlidesId, 6, 12);
        inputs->setSequencePosition(ListId, 2, 5);
        media->first(SlidesId);
        media->first(ListId);
        QCOMPARE(engine->sequenceSteps, (QList<QPair<InputId, int>>{{SlidesId, -6}, {ListId, -2}}));

        engine->sequenceSteps.clear();
        inputs->setSequencePosition(SlidesId, 0, 12);
        inputs->setSequencePosition(ListId, 0, 5);
        media->first(SlidesId);
        media->first(ListId);
        QVERIFY(engine->sequenceSteps.isEmpty());
        QCOMPARE(engine->mediaCommands, (QList<QPair<InputId, MediaCommand>>{{ListId, MediaCommand::Restart}}));
    }

    // Hinário: Reiniciar roda a ação "primeira" do plugin, nunca o motor.
    void firstOnPluginRunsItsFirstAction()
    {
        StepRecorder plugins;
        media->setPluginActions(&plugins);
        inputs->setSequencePosition(PluginId, 4, 17);
        media->first(PluginId);
        QCOMPARE(plugins.firsts, QList<InputId>{PluginId});
        QVERIFY(engine->sequenceSteps.isEmpty());
        media->setPluginActions(nullptr);
    }

    void previousOnSlidesStepsBack()
    {
        media->previous(SlidesId);
        QCOMPARE(engine->sequenceSteps, (QList<QPair<InputId, int>>{{SlidesId, -1}}));
    }

    void statusFormatsTimes()
    {
        playing(VideoId, 12400, 40000);
        const QVariantMap status = media->status(VideoId);
        QCOMPARE(status.value(QStringLiteral("timeline")).toBool(), true);
        QCOMPARE(status.value(QStringLiteral("stepping")).toBool(), false);
        QCOMPARE(status.value(QStringLiteral("playing")).toBool(), true);
        QCOMPARE(status.value(QStringLiteral("looping")).toBool(), true);
        QCOMPARE(status.value(QStringLiteral("seekable")).toBool(), true);
        QCOMPARE(status.value(QStringLiteral("elapsedText")).toString(), QStringLiteral("0:12"));
        QCOMPARE(status.value(QStringLiteral("remainingText")).toString(), QStringLiteral("-0:27"));
        QCOMPARE(status.value(QStringLiteral("progress")).toDouble(), 0.31);
    }

    void statusWithoutDurationIsNotSeekable()
    {
        const QVariantMap status = media->status(VideoId);
        QCOMPARE(status.value(QStringLiteral("seekable")).toBool(), false);
        QCOMPARE(status.value(QStringLiteral("elapsedText")).toString(), QString());
        QCOMPARE(status.value(QStringLiteral("progress")).toDouble(), 0.0);
    }

    void statusOfSlidesShowsPage()
    {
        inputs->setSequencePosition(SlidesId, 1, 9);
        const QVariantMap status = media->status(SlidesId);
        QCOMPARE(status.value(QStringLiteral("slides")).toBool(), true);
        QCOMPARE(status.value(QStringLiteral("timeline")).toBool(), false);
        QCOMPARE(status.value(QStringLiteral("itemNumber")).toInt(), 2);
        QCOMPARE(status.value(QStringLiteral("itemCount")).toInt(), 9);
    }

    void formatsHoursAndMinutes()
    {
        QCOMPARE(MediaTime::format(-5), QStringLiteral("0:00"));
        QCOMPARE(MediaTime::format(7999), QStringLiteral("0:07"));
        QCOMPARE(MediaTime::format(754000), QStringLiteral("12:34"));
        QCOMPARE(MediaTime::format(3723000), QStringLiteral("1:02:03"));
    }

    // Repetir no ar: muda o "loop" do input e manda ao motor na mesma fonte, sem updateInput
    // (que refaria a fonte e recomeçaria o vídeo).
    void toggleLoopChangesTheVideoWithoutRecreatingIt()
    {
        QSignalSpy spy(media, &MediaController::changed);
        QSignalSpy roles(inputs, &QAbstractItemModel::dataChanged);
        media->toggleLoop(VideoId);
        QCOMPARE(engine->loopingCalls, (QList<QPair<InputId, bool>>{{VideoId, false}}));
        QVERIFY(!inputs->find(VideoId)->settings.value(QStringLiteral("loop")).toBool());
        QVERIFY(!media->status(VideoId).value(QStringLiteral("looping")).toBool());
        QCOMPARE(spy.size(), 1);
        QVERIFY(engine->updatedInputs.isEmpty());
        // Só o papel que mudou (quem ouve o modelo inteiro, como API e stingers, não reage).
        QCOMPARE(roles.size(), 1);
        QCOMPARE(roles.first().at(2).value<QList<int>>(), QList<int>{InputModel::SettingsRole});

        media->toggleLoop(VideoId);
        QCOMPARE(engine->loopingCalls.last(), qMakePair(VideoId, true));
        QVERIFY(media->status(VideoId).value(QStringLiteral("looping")).toBool());
    }

    // Lista (repetição da sequência), outros tipos e ids desconhecidos: nada muda.
    void toggleLoopIgnoresEverythingButVideo()
    {
        for (int id : {CameraId, ListId, SlidesId, 99, int(NoInput)})
            media->toggleLoop(id);
        QVERIFY(engine->loopingCalls.isEmpty());
        QVERIFY(!inputs->find(ListId)->settings.contains(QStringLiteral("loop")));
        QVERIFY(media->status(VideoId).value(QStringLiteral("loopable")).toBool());
        QVERIFY(!media->status(ListId).value(QStringLiteral("loopable")).toBool());
    }

    void announcesChangesOfMediaInputs()
    {
        QSignalSpy spy(media, &MediaController::changed);
        playing(VideoId, 1000, 2000);
        inputs->setSequencePosition(ListId, 2, 5);
        QCOMPARE(spy.size(), 2);
        QCOMPARE(spy.at(0).at(0).toInt(), VideoId);
        QCOMPARE(spy.at(1).at(0).toInt(), ListId);
    }
};

QTEST_GUILESS_MAIN(TestMediaController)
#include "tst_mediacontroller.moc"
