#include "MediaPaths.h"
#include "ProjectSerializer.h"
#include "TransitionButtons.h"
#include "TransitionEdit.h"
#include "TransitionFallback.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>

using namespace fourclip;

namespace {

TransitionSpec stinger(const QString &video, int durationMs = 1500)
{
    TransitionSpec spec = TransitionSpec::of(TransitionKind::Stinger, durationMs);
    spec.stinger.videoPath = video;
    return spec;
}

Project roundTrip(const Project &project)
{
    Project loaded;
    QString error;
    const bool ok = ProjectSerializer::fromJson(ProjectSerializer::toJson(project), &loaded, &error);
    Q_ASSERT(ok);
    return loaded;
}

} // namespace

class TestTransitions : public QObject
{
    Q_OBJECT

private slots:
    void defaultsAreTheFourClassicButtons()
    {
        const TransitionButtons buttons = TransitionButtonList::defaults();
        QCOMPARE(buttons[0], TransitionSpec::of(TransitionKind::Fade, 500));
        QCOMPARE(buttons[1], TransitionSpec::of(TransitionKind::Merge, 1000));
        QCOMPARE(buttons[2].kind, TransitionKind::Wipe);
        QCOMPARE(buttons[2].durationMs, 800);
        QCOMPARE(buttons[2].wipeDirection, WipeDirection::Left);
        QCOMPARE(buttons[3].kind, TransitionKind::Stinger);
        QCOMPARE(buttons[3].durationMs, 1200);
        QVERIFY(!buttons[3].stinger.hasVideo());
        QCOMPARE(TransitionButtonList::names(buttons),
                 (QStringList{QStringLiteral("Fade"), QStringLiteral("Merge"), QStringLiteral("Wipe"),
                              QStringLiteral("Stinger")}));
    }

    void normalizedKeepsLimits()
    {
        QCOMPARE(TransitionSpec::of(TransitionKind::Cut, 700).durationMs, 0);
        QCOMPARE(TransitionSpec::of(TransitionKind::Fade, 0).durationMs, TransitionSpec::MinDurationMs);
        QCOMPARE(TransitionSpec::of(TransitionKind::Fade, 99999).durationMs, TransitionSpec::MaxDurationMs);

        TransitionSpec spec = stinger(QStringLiteral("/a.mov"));
        spec.stinger.cutPoint = 150;
        QCOMPARE(spec.normalized().stinger.cutPoint, 100); // %
        spec.stinger.cutPointUnit = CutPointUnit::Milliseconds;
        spec.stinger.cutPoint = -5;
        QCOMPARE(spec.normalized().stinger.cutPoint, 0);
    }

    void repeatedKindsAreNumbered()
    {
        TransitionButtons buttons = TransitionButtonList::defaults();
        buttons[1] = stinger(QStringLiteral("/a.mov"));
        QCOMPARE(TransitionButtonList::names(buttons),
                 (QStringList{QStringLiteral("Fade"), QStringLiteral("Stinger 1"), QStringLiteral("Wipe"),
                              QStringLiteral("Stinger 2")}));
        QCOMPARE(TransitionButtonList::indexNamed(buttons, QStringLiteral("stinger 2")), std::optional<int>(3));
        // Nome antigo (de antes da numeração) vale o primeiro botão do tipo.
        QCOMPARE(TransitionButtonList::indexNamed(buttons, QStringLiteral("Stinger")), std::optional<int>(1));
        QVERIFY(!(TransitionButtonList::indexNamed(buttons, QStringLiteral("Merge"))).has_value());
        QCOMPARE(TransitionButtonList::indexOfKind(buttons, TransitionKind::Stinger, 2), std::optional<int>(3));
        QVERIFY(!(TransitionButtonList::indexOfKind(buttons, TransitionKind::Stinger, 3)).has_value());
    }

    void specMapRoundTripAndTolerance()
    {
        TransitionSpec spec = stinger(QStringLiteral("/m/logo.mov"), 2000);
        spec.wipeDirection = WipeDirection::Down;
        spec.stinger.cutPointUnit = CutPointUnit::Milliseconds;
        spec.stinger.cutPoint = 640;
        spec.stinger.audioPath = QStringLiteral("/m/whoosh.wav");
        QCOMPARE(TransitionSpec::fromMap(spec.toMap()), spec);

        const TransitionSpec partial = TransitionSpec::fromMap({{QStringLiteral("kind"), QStringLiteral("Wipe")}});
        QCOMPARE(partial.kind, TransitionKind::Wipe);
        QCOMPARE(partial.durationMs, TransitionSpec::DefaultDurationMs);
        QCOMPARE(partial.wipeDirection, WipeDirection::Left);

        QVERIFY(!(Transitions::optionalFromMap({})).has_value());
        QVERIFY(!(Transitions::optionalFromMap({{QStringLiteral("kind"), QStringLiteral("Bogus")}})).has_value());
    }

    void oldPresetGetsDefaultButtons()
    {
        const QByteArray json = R"({"fourclip": 1, "name": "Antigo", "inputs": [
            {"id": 1, "name": "Câmera", "kind": "Camera"}]})";
        Project project;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(json, &project, &error));
        QCOMPARE(project.transitions, TransitionButtonList::defaults());
        QVERIFY(!(project.inputs.constFirst().transition).has_value());
    }

    void presetRoundTripKeepsButtonsAndInputTransition()
    {
        Project project;
        project.transitions[0] = TransitionSpec::of(TransitionKind::Cut, 0);
        project.transitions[2].wipeDirection = WipeDirection::Up;
        project.transitions[3] = stinger(QStringLiteral("/m/s.mov"));
        Input input;
        input.id = 1;
        input.name = QStringLiteral("Câmera");
        input.transition = TransitionSpec::of(TransitionKind::Merge, 1500);
        project.inputs = {input};

        const Project loaded = roundTrip(project);
        QCOMPARE(loaded.transitions, project.transitions);
        QCOMPARE(loaded.inputs.constFirst().transition, input.transition);

        const QJsonObject root = QJsonDocument::fromJson(ProjectSerializer::toJson(project)).object();
        QCOMPARE(int(root.value(QStringLiteral("transitions")).toArray().size()), TransitionButtonCount);
    }

    void shortListFillsWithDefaultsAndBadItemsAreIgnored()
    {
        const QVariantList list{QVariantMap{{QStringLiteral("kind"), QStringLiteral("Cut")}},
                                QVariantMap{{QStringLiteral("kind"), QStringLiteral("Nope")}}};
        const TransitionButtons buttons = TransitionButtonList::fromList(list);
        QCOMPARE(buttons[0], TransitionSpec::cut());
        QCOMPARE(buttons[1], TransitionButtonList::defaults()[1]);
        QCOMPARE(buttons[3], TransitionButtonList::defaults()[3]);
    }

    void stingerFallsBackToFadeWithSameDuration()
    {
        const auto noFiles = [](const QString &) { return false; };
        const auto allFiles = [](const QString &) { return true; };

        const PlayableTransition noVideo = PlayableTransition::of(stinger({}, 1200), allFiles);
        QCOMPARE(noVideo.fallback, PlayableTransition::Fallback::NoVideo);
        QCOMPARE(noVideo.spec, TransitionSpec::of(TransitionKind::Fade, 1200));

        const PlayableTransition missing = PlayableTransition::of(stinger(QStringLiteral("/x.mov"), 900), noFiles);
        QCOMPARE(missing.fallback, PlayableTransition::Fallback::MissingVideo);
        QCOMPARE(missing.spec, TransitionSpec::of(TransitionKind::Fade, 900));

        const TransitionSpec ok = stinger(QStringLiteral("/x.mov"));
        QCOMPARE(PlayableTransition::of(ok, allFiles).spec, ok);
        QCOMPARE(PlayableTransition::of(TransitionSpec::cut(), noFiles).fallback, PlayableTransition::Fallback::None);
    }

    void stingerFilesAreProjectMedia()
    {
        Project project;
        project.transitions[3] = stinger(QStringLiteral("/m/s.mov"));
        project.transitions[3].stinger.audioPath = QStringLiteral("/m/s.wav");
        project.transitions[1] = stinger(QStringLiteral("/m/s.mov")); // repetido conta uma vez
        Input input;
        input.id = 1;
        input.transition = stinger(QStringLiteral("/m/in.mov"));
        project.inputs = {input};

        QCOMPARE(MediaPaths::filesOf(project), (QStringList{QStringLiteral("/m/in.mov"), QStringLiteral("/m/s.mov"),
                                                            QStringLiteral("/m/s.wav")}));

        MediaPaths::mapFiles(project, [](const QString &file) { return file.mid(3); });
        QCOMPARE(project.transitions[3].stinger.videoPath, QStringLiteral("s.mov"));
        QCOMPARE(project.transitions[3].stinger.audioPath, QStringLiteral("s.wav"));
        QCOMPARE(project.inputs.constFirst().transition->stinger.videoPath, QStringLiteral("in.mov"));
    }

    void nonStingerKeepsPathButItIsNotMedia()
    {
        TransitionSpec spec = stinger(QStringLiteral("/m/s.mov"));
        spec.kind = TransitionKind::Fade;
        QVERIFY(MediaPaths::filesOf(spec).isEmpty());
    }

    void editAppliesOneFieldAndNormalizes()
    {
        const TransitionSpec fade = TransitionSpec::of(TransitionKind::Fade, 500);
        QCOMPARE(TransitionEdit::apply(fade, QStringLiteral("durationMs"), 99999).durationMs, TransitionSpec::MaxDurationMs);
        QCOMPARE(TransitionEdit::apply(fade, QStringLiteral("wipeDirection"), QStringLiteral("down")).wipeDirection,
                 WipeDirection::Down);
        QCOMPARE(TransitionEdit::apply(fade, QStringLiteral("video"), QStringLiteral("file:///a/b.mov")).stinger.videoPath,
                 QStringLiteral("/a/b.mov"));
        QCOMPARE(TransitionEdit::apply(fade, QStringLiteral("cutPoint"), 150).stinger.cutPoint,
                 StingerSettings::MaxCutPointPercent);

        const TransitionSpec cut = TransitionEdit::apply(fade, QStringLiteral("kind"), QStringLiteral("cut"));
        QCOMPARE(cut.durationMs, 0);
        QCOMPARE(TransitionEdit::apply(cut, QStringLiteral("kind"), QStringLiteral("Merge")).durationMs,
                 TransitionSpec::DefaultDurationMs);
    }

    // 50 % não vira 50 ms (corte no começo do vídeo), nem 800 ms vira 100 % (corte no fim).
    void changingCutPointUnitResetsTheValue()
    {
        TransitionSpec stinger = TransitionSpec::of(TransitionKind::Stinger, 500);
        stinger.stinger.cutPoint = 50;
        const TransitionSpec inMs =
            TransitionEdit::apply(stinger, QStringLiteral("cutPointUnit"), QStringLiteral("ms"));
        QCOMPARE(inMs.stinger.cutPoint, StingerSettings::DefaultCutPointMs);

        TransitionSpec late = inMs;
        late.stinger.cutPoint = 800;
        const TransitionSpec inPercent =
            TransitionEdit::apply(late, QStringLiteral("cutPointUnit"), QStringLiteral("percent"));
        QCOMPARE(inPercent.stinger.cutPoint, StingerSettings::DefaultCutPointPercent);
        // A mesma unidade não mexe no valor.
        const TransitionSpec same = TransitionEdit::apply(late, QStringLiteral("cutPointUnit"), QStringLiteral("ms"));
        QCOMPARE(same.stinger.cutPoint, 800);
    }

    void editIgnoresUnknownFieldsAndValues()
    {
        const TransitionSpec fade = TransitionSpec::of(TransitionKind::Fade, 700);
        QCOMPARE(TransitionEdit::apply(fade, QStringLiteral("cor"), 1), fade);
        QCOMPARE(TransitionEdit::apply(fade, QStringLiteral("kind"), QStringLiteral("Dissolve")), fade);
        QCOMPARE(TransitionEdit::apply(fade, QStringLiteral("durationMs"), QStringLiteral("rápido")), fade);
        QCOMPARE(TransitionEdit::apply(fade, QStringLiteral("cutPointUnit"), QStringLiteral("quadros")), fade);
    }
};

QTEST_GUILESS_MAIN(TestTransitions)
#include "tst_transitions.moc"
