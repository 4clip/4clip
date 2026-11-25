#include "DemoProject.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "StingerPreload.h"
#include "TransitionButtons.h"
#include "TransitionsController.h"

#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

namespace {

constexpr int StingerButton = 3;
constexpr int WaitMs = StingerPreload::DebounceMs * 4;
const QString VideoA = QStringLiteral("/midia/abertura.mov");
const QString VideoB = QStringLiteral("/midia/louvor.mov");
const QString GoneVideo = QStringLiteral("/midia/sumiu.mov");

StingerSettings stingerOf(const QString &video, int cutPointPercent = StingerSettings::DefaultCutPointPercent)
{
    StingerSettings stinger;
    stinger.videoPath = video;
    stinger.cutPoint = cutPointPercent;
    return stinger;
}

TransitionSpec stingerSpec(const QString &video, int cutPointPercent = StingerSettings::DefaultCutPointPercent)
{
    TransitionSpec spec = TransitionSpec::of(TransitionKind::Stinger, 800);
    spec.stinger = stingerOf(video, cutPointPercent);
    return spec;
}

} // namespace

// Quais stingers o motor pré-carrega: os dos botões e os das transições dos inputs, sem
// repetidos, só os que rodariam como Stinger; refeito ao abrir o preset e ao editar.
class TestStingerPreload : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    TransitionsController *transitions = nullptr;
    StingerPreload *preload = nullptr;

    void setInputTransition(InputId id, const std::optional<TransitionSpec> &spec)
    {
        Input input = *inputs->find(id);
        input.transition = spec;
        inputs->replace(input);
    }

    // Abre um "preset": botão 4 com o vídeo A, input 1 com o B e input 2 de novo com o A.
    void openPreset()
    {
        QList<Input> list = makeDemoProject().inputs;
        list[0].transition = stingerSpec(VideoB);
        list[1].transition = stingerSpec(VideoA);
        list[2].transition = stingerSpec(GoneVideo); // o arquivo sumiu: vira Fade, nada a abrir
        inputs->setInputs(list);
        TransitionButtons buttons = TransitionButtonList::defaults();
        buttons[StingerButton] = stingerSpec(VideoA);
        transitions->reset(buttons);
    }

    QList<StingerSettings> lastPreload() const
    {
        return engine->stingerPreloads.isEmpty() ? QList<StingerSettings>{} : engine->stingerPreloads.constLast();
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        const auto exists = [](const QString &file) { return file == VideoA || file == VideoB; };
        transitions = new TransitionsController(exists, this);
        preload = new StingerPreload({engine, inputs, transitions, exists}, this);
    }

    void cleanup()
    {
        delete preload;
        delete transitions;
        delete inputs;
        delete engine;
    }

    // Os botões primeiro, depois os inputs na ordem da grade; o mesmo stinger uma vez só.
    void openingPresetPreloadsEachStingerOnce()
    {
        openPreset();
        QTRY_COMPARE_WITH_TIMEOUT(engine->stingerPreloads.size(), 1, WaitMs);
        QCOMPARE(lastPreload(), (QList<StingerSettings>{stingerOf(VideoA), stingerOf(VideoB)}));
        QCOMPARE(preload->wanted(), lastPreload());
    }

    // O botão padrão (Stinger sem vídeo) e as outras transições não abrem nada.
    void nothingToPreloadSendsNothing()
    {
        inputs->setInputs(makeDemoProject().inputs);
        transitions->reset(TransitionButtonList::defaults());
        QTest::qWait(WaitMs);
        QVERIFY(engine->stingerPreloads.isEmpty());
    }

    void editingButtonRedoesTheList()
    {
        openPreset();
        QTRY_COMPARE_WITH_TIMEOUT(engine->stingerPreloads.size(), 1, WaitMs);

        transitions->setCutPoint(StingerButton, 30); // outro ponto de corte: outro stinger
        transitions->setCutPoint(StingerButton, 40); // juntado com o anterior
        QTRY_COMPARE_WITH_TIMEOUT(engine->stingerPreloads.size(), 2, WaitMs);
        QCOMPARE(lastPreload(), (QList<StingerSettings>{stingerOf(VideoA, 40), stingerOf(VideoB), stingerOf(VideoA)}));

        transitions->setDuration(StingerButton, 1200); // não muda o que abrir
        QTest::qWait(WaitMs);
        QCOMPARE(engine->stingerPreloads.size(), 2);
    }

    void editingInputTransitionRedoesTheList()
    {
        openPreset();
        QTRY_COMPARE_WITH_TIMEOUT(engine->stingerPreloads.size(), 1, WaitMs);

        setInputTransition(inputs->inputs().at(0).id, std::nullopt); // o B só estava neste input
        QTRY_COMPARE_WITH_TIMEOUT(engine->stingerPreloads.size(), 2, WaitMs);
        QCOMPARE(lastPreload(), (QList<StingerSettings>{stingerOf(VideoA)}));

        transitions->setKind(StingerButton, QStringLiteral("Fade"));
        setInputTransition(inputs->inputs().at(1).id, std::nullopt);
        QTRY_COMPARE_WITH_TIMEOUT(engine->stingerPreloads.size(), 3, WaitMs);
        QVERIFY(lastPreload().isEmpty()); // nada mais usa stinger: o motor solta tudo
    }

    // Tempo de mídia e sinal mudam várias vezes por segundo: não refazem a lista.
    void runtimeChangesAreIgnored()
    {
        openPreset();
        QTRY_COMPARE_WITH_TIMEOUT(engine->stingerPreloads.size(), 1, WaitMs);
        const InputId first = inputs->inputs().constFirst().id;
        inputs->setMediaStatus(first, 1000, 5000, int(MediaState::Playing));
        inputs->setSignal(first, 2);
        QTest::qWait(WaitMs);
        QCOMPARE(engine->stingerPreloads.size(), 1);
    }
};

QTEST_MAIN(TestStingerPreload)
#include "tst_stingerpreload.moc"
