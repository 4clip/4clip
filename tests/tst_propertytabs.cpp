#include "DemoProject.h"
#include "FakeEngine.h"
#include "InputDraft.h"
#include "InputModel.h"
#include "InputsController.h"
#include "OverlayController.h"
#include "ProjectSerializer.h"
#include "SwitcherController.h"

#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

// Abas do painel de propriedades: rascunho de ida e volta e o que o controlador manda
// ao motor quando só uma aba muda.
class TestPropertyTabs : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    InputsController *library = nullptr;

    static Input inputWithAllTabs()
    {
        Input input;
        input.id = 3;
        input.name = QStringLiteral("Câmera");
        input.image.brightness = 0.25;
        input.image.chroma = {true, QColor(0x00, 0x00, 0xFF), 40, 12};
        input.image.luma = {true, 20, 5};
        input.placement = {0.5, -0.5, 0.25, 15.0, {10, 20, 30, 40}};
        input.audio = {6.0, 120, true, false, true, -3.0, 2.5, 4.0};
        input.layers = {{9, {0.3, 0.62, 0.62, 0.0, {}}}};
        input.triggers = {{Trigger::When::OnAir, Trigger::Action::OverlayIn, 1, 9, {}, {}},
                          {Trigger::When::OffAir, Trigger::Action::StopRecording, 0, NoInput, {}, {}}};
        return input;
    }

    // Rascunho do input com o ganho mudado: uma edição qualquer no painel.
    QVariantMap draftWithGain(InputId id) const
    {
        Input input = *inputs->find(id);
        input.audio.gainDb = -3.0;
        return InputDraft::fromInput(input);
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        inputs->setInputs(makeDemoProject().inputs);
        switcher = new SwitcherController(engine, inputs, new TransitionsController(this), this);
        overlays = new OverlayController(engine, inputs, this);
        library = new InputsController(engine, inputs, switcher, overlays, this);
    }

    void cleanup()
    {
        delete library;
        delete overlays;
        delete switcher;
        delete inputs;
        delete engine;
    }

    void draftRoundTripKeepsEveryTab()
    {
        const Input original = inputWithAllTabs();
        const Input back = InputDraft::toInput(InputDraft::fromInput(original), original.id);

        QCOMPARE(back.image, original.image);
        QCOMPARE(back.placement, original.placement);
        QCOMPARE(back.audio, original.audio);
        QCOMPARE(back.layers, original.layers);
        QCOMPARE(back.triggers, original.triggers);
    }

    void missingTabsGetNeutralDefaults()
    {
        const Input input = InputDraft::toInput({{QStringLiteral("name"), QStringLiteral("X")}}, 1);

        QVERIFY(input.image.isNeutralColor());
        QVERIFY(!input.image.chroma.enabled);
        QVERIFY(!input.image.luma.enabled);
        QVERIFY(input.placement.isIdentity());
        QCOMPARE(input.audio, InputAudio());
        QVERIFY(input.layers.isEmpty());
        QVERIFY(input.triggers.isEmpty());
    }

    void equalizerRoundTripsInDraftAndPreset()
    {
        Project project;
        project.inputs = {inputWithAllTabs()};
        Project back;
        QString error;
        QVERIFY2(ProjectSerializer::fromJson(ProjectSerializer::toJson(project), &back, &error), qPrintable(error));
        QCOMPARE(back.inputs.size(), 1);
        const InputAudio &audio = back.inputs.first().audio;
        QVERIFY(audio.equalizer);
        QCOMPARE(audio.eqLowDb, -3.0);
        QCOMPARE(audio.eqMidDb, 2.5);
        QCOMPARE(audio.eqHighDb, 4.0);
        QCOMPARE(audio, project.inputs.first().audio);
    }

    // Preset de antes do equalizador: desligado e plano, o resto da aba como estava.
    void oldPresetHasEqualizerOffAndFlat()
    {
        const InputAudio audio = InputAudio::fromMap(
            {{QStringLiteral("gainDb"), 3.0}, {QStringLiteral("compressor"), true}});
        QVERIFY(!audio.equalizer);
        QCOMPARE(audio.eqLowDb, 0.0);
        QCOMPARE(audio.eqMidDb, 0.0);
        QCOMPARE(audio.eqHighDb, 0.0);
        QCOMPARE(audio.gainDb, 3.0);
        QVERIFY(audio.compressor);
    }

    void equalizerGainsAreClamped()
    {
        const InputAudio audio = InputAudio::fromMap(
            {{QStringLiteral("eqLowDb"), 50.0}, {QStringLiteral("eqMidDb"), -50.0}, {QStringLiteral("eqHighDb"), 7.5}});
        QCOMPARE(audio.eqLowDb, InputAudio::MaxEqDb);
        QCOMPARE(audio.eqMidDb, InputAudio::MinEqDb);
        QCOMPARE(audio.eqHighDb, 7.5);
    }

    // Mexer numa banda é só a aba Áudio: vai ao motor sem recriar a fonte.
    void equalizerChangeGoesToSetInputAudioOnly()
    {
        Input input = *inputs->find(1);
        input.audio.equalizer = true;
        input.audio.eqMidDb = -6.0;
        QVERIFY(library->update(1, InputDraft::fromInput(input)));

        QCOMPARE(engine->audioCalls.size(), 1);
        QCOMPARE(engine->audioCalls.first().second.eqMidDb, -6.0);
        QVERIFY(engine->audioCalls.first().second.equalizer);
        QVERIFY(engine->updatedInputs.isEmpty());
    }

    void unknownTriggerNamesAreIgnored()
    {
        const QVariantList list{QVariantMap{{QStringLiteral("when"), QStringLiteral("someday")},
                                            {QStringLiteral("action"), QStringLiteral("overlayIn")}}};
        QVERIFY(Trigger::fromList(list).isEmpty());
    }

    void changingOnlyATabDoesNotRecreateTheSource()
    {
        QVariantMap draft = library->draftFor(1);
        QVariantMap image = draft.value(QStringLiteral("image")).toMap();
        image.insert(QStringLiteral("brightness"), 0.4);
        draft.insert(QStringLiteral("image"), image);

        QVERIFY(library->update(1, draft));

        QVERIFY(engine->updatedInputs.isEmpty());
        QCOMPARE(engine->imageCalls.size(), 1);
        QCOMPARE(engine->imageCalls.first().first, 1);
        QCOMPARE(engine->imageCalls.first().second.brightness, 0.4);
        QVERIFY(engine->placementCalls.isEmpty());
        QVERIFY(engine->audioCalls.isEmpty());
        QVERIFY(engine->layerCalls.isEmpty());
    }

    // Enquadramento na mesma fonte: a câmera no ar não pisca. Falhava antes: a chave nova nas
    // settings recriava a câmera (updateInput).
    void changingFrameFitDoesNotRecreateTheSource()
    {
        QVariantMap draft = library->draftFor(1);
        QVariantMap settings = draft.value(QStringLiteral("settings")).toMap();
        settings.insert(QStringLiteral("frameFit"), QStringLiteral("fill"));
        draft.insert(QStringLiteral("settings"), settings);

        QVERIFY(library->update(1, draft));

        QVERIFY(engine->updatedInputs.isEmpty());
        QCOMPARE(engine->frameFitCalls.size(), 1);
        QCOMPARE(engine->frameFitCalls.first().first, 1);
        QCOMPARE(engine->frameFitCalls.first().second, FrameFit::Fill);
        QCOMPARE(inputs->find(1)->settings.value(QStringLiteral("frameFit")).toString(), QStringLiteral("fill"));
    }

    // A resolução é da fonte: a câmera reabre no formato novo.
    void changingResolutionRecreatesTheCamera()
    {
        engine->fakeResolutions = {QStringLiteral("1920x1080"), QStringLiteral("1280x720")};
        QVariantMap draft = library->draftFor(1);
        QVariantMap settings = draft.value(QStringLiteral("settings")).toMap();
        settings.insert(QStringLiteral("resolution"), QStringLiteral("1280x720"));
        draft.insert(QStringLiteral("settings"), settings);

        QVERIFY(library->update(1, draft));

        QCOMPARE(engine->updatedInputs, QList<InputId>{1});
        QVERIFY(engine->frameFitCalls.isEmpty());
    }

    // Resolução gravada que a câmera não aceita já abre na automática: escolher "Automática" não
    // reabre a câmera no ar. Falhava antes: o texto cru ("3840x2160" contra "auto") recriava a fonte.
    void unsupportedResolutionToAutoDoesNotRecreate()
    {
        engine->fakeResolutions = {QStringLiteral("1920x1080")};
        QVariantMap draft = library->draftFor(1);
        QVariantMap settings = draft.value(QStringLiteral("settings")).toMap();
        settings.insert(QStringLiteral("resolution"), QStringLiteral("3840x2160"));
        draft.insert(QStringLiteral("settings"), settings);
        QVERIFY(library->update(1, draft));
        QVERIFY(engine->updatedInputs.isEmpty());

        settings.insert(QStringLiteral("resolution"), QStringLiteral("auto"));
        draft.insert(QStringLiteral("settings"), settings);
        QVERIFY(library->update(1, draft));

        QVERIFY(engine->updatedInputs.isEmpty());
        QCOMPARE(inputs->find(1)->settings.value(QStringLiteral("resolution")).toString(), QStringLiteral("auto"));
    }

    // Sem mexer no enquadramento, nada vai ao motor (outra aba mudou).
    void otherTabsDoNotSendFrameFit()
    {
        QVERIFY(library->update(1, draftWithGain(1)));
        QVERIFY(engine->frameFitCalls.isEmpty());
    }

    void eachTabGoesToItsOwnCommand()
    {
        Input input = *inputs->find(1);
        input.placement.zoom = 0.5;
        input.audio.gainDb = -3.0;
        input.layers = {{9, {}}};
        QVERIFY(library->update(1, InputDraft::fromInput(input)));

        QCOMPARE(engine->placementCalls.size(), 1);
        QCOMPARE(engine->audioCalls.size(), 1);
        QCOMPARE(engine->layerCalls.size(), 1);
        QVERIFY(engine->imageCalls.isEmpty());
        QVERIFY(engine->updatedInputs.isEmpty());
    }

    // ♪ do cartão: o mudo vai ao modelo e ao motor, sem recriar a fonte; id inválido não faz nada.
    // Falhava antes: o mudo ficava só no modelo e o som do input continuava no Master.
    void cardMuteGoesToTheEngine()
    {
        library->toggleMute(1);
        QVERIFY(inputs->find(1)->muted);
        library->toggleMute(1);
        library->toggleMute(12345);

        QCOMPARE(engine->inputMuteCalls, (QList<QPair<InputId, bool>>{{1, true}, {1, false}}));
        QVERIFY(!inputs->find(1)->muted);
        QVERIFY(engine->updatedInputs.isEmpty());
    }

    // O painel de propriedades guarda o rascunho de quando abriu; o ♪ do cartão com o painel
    // aberto e depois uma edição no painel não desfazem o mudo (nem calam um input sem mudo).
    void staleDraftKeepsTheCardMute()
    {
        const QVariantMap openedDraft = draftWithGain(1);
        library->toggleMute(1);
        engine->inputMuteCalls.clear();

        QVERIFY(library->update(1, openedDraft));
        QVERIFY(inputs->find(1)->muted);
        QVERIFY(engine->inputMuteCalls.isEmpty());
        QCOMPARE(engine->audioCalls.size(), 1);

        Input muted = *inputs->find(1);
        muted.muted = true;
        library->toggleMute(1); // sem mudo agora; um rascunho com mudo não cala
        QVERIFY(library->update(1, InputDraft::fromInput(muted)));
        QVERIFY(!inputs->find(1)->muted);
    }

    void removingAnInputDropsLayersAndTriggersThatUseIt()
    {
        Input host = *inputs->find(1);
        host.layers = {{9, {}}, {5, {}}};
        host.triggers = {{Trigger::When::OnAir, Trigger::Action::OverlayIn, 0, 9, {}, {}},
                         {Trigger::When::OffAir, Trigger::Action::OverlayOut, 0, NoInput, {}, {}}};
        QVERIFY(library->update(1, InputDraft::fromInput(host)));
        engine->layerCalls.clear();

        library->remove(9);

        const Input *after = inputs->find(1);
        QCOMPARE(after->layers.size(), 1);
        QCOMPARE(after->layers.first().input, 5);
        QCOMPARE(after->triggers.size(), 1);
        QCOMPARE(after->triggers.first().action, Trigger::Action::OverlayOut);
        QCOMPARE(engine->layerCalls.size(), 1);
        QCOMPARE(engine->layerCalls.first().first, 1);
    }
};

QTEST_GUILESS_MAIN(TestPropertyTabs)
#include "tst_propertytabs.moc"
