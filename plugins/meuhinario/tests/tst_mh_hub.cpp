#include "FakeHost.h"

#include "Actions.h"
#include "HymnEvents.h"
#include "LibraryStore.h"
#include "MeuHinarioPlugin.h"
#include "MeuHinarioClient.h"
#include "PresentationHub.h"

#include <QFileInfo>
#include <QImage>
#include <QTest>

using namespace fourclip;
using namespace fourclip::meuhinario;
using fourclip::plugincommon::test::FakeHost;

namespace {

// Sem rede: nenhum pedido sai (o client não tem token).
class NoTransport final : public ApiTransport
{
public:
    void send(const ApiRequest &, const QObject *, TransportCallback) override {}
};

Hymn hymn15()
{
    Hymn hymn;
    hymn.id = 15;
    hymn.number = 15;
    hymn.name = QStringLiteral("Hino de teste");
    hymn.hymnalId = 1;
    hymn.lyric = QStringLiteral("a1\na2\na3\na4\n\n*c1\n*c2\n\nb1\nb2\nb3\nb4");
    return hymn;
}

Hymn hymn42()
{
    Hymn hymn = hymn15();
    hymn.id = 42;
    hymn.number = 42;
    return hymn;
}

PresentationSetting setting(int id, int lines, PresentationSetting::Style style)
{
    PresentationSetting value;
    value.id = id;
    value.name = QStringLiteral("Config %1").arg(id);
    value.linesPerSlide = lines;
    value.style = style;
    return value;
}

QVariantMap stateWith(int settingId)
{
    return {{QStringLiteral("setting"), settingId}};
}

} // namespace

class TestHub : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        m_host = std::make_unique<FakeHost>();
        m_store = std::make_unique<LibraryStore>(m_host->storagePath() + QStringLiteral("/library"));
        m_store->upsertHymn(hymn15());
        m_store->upsertHymn(hymn42());
        m_store->saveSettings({setting(1, 4, PresentationSetting::Style::Fullscreen),
                               setting(2, 2, PresentationSetting::Style::LowerThird)});
        m_client = std::make_unique<MeuHinarioClient>(&m_transport);
        m_source = std::make_unique<HymnSource>(m_client.get(), m_store.get());
        m_hub = std::make_unique<PresentationHub>(m_host.get(), m_source.get(), m_store.get(),
                                                  m_host->storagePath() + QStringLiteral("/frames"));
    }

    void newInputsShareTheMainPresentation()
    {
        m_host->addInput(1, stateWith(1));
        m_host->addInput(2, stateWith(2));
        m_hub->syncInputs();
        m_hub->presentHymn(15);

        QCOMPARE(m_hub->inputView(1).value(QStringLiteral("hymn")).toMap().value(QStringLiteral("id")).toInt(), 15);
        QCOMPARE(m_hub->inputView(2).value(QStringLiteral("hymn")).toMap().value(QStringLiteral("id")).toInt(), 15);
        QVERIFY(m_hub->inputView(1).value(QStringLiteral("visible")).toBool());
    }

    void telaoAndCameraStayOnTheSameStanza()
    {
        m_host->addInput(1, stateWith(1)); // 4 linhas por tela
        m_host->addInput(2, stateWith(2)); // 2 linhas por tela
        m_hub->syncInputs();
        m_hub->presentHymn(15);

        QVERIFY(m_hub->runAction(Actions::Next, 2)); // câmera: a3/a4, ainda a 1ª estrofe
        QCOMPARE(m_hub->inputView(1).value(QStringLiteral("index")).toInt(), 0);
        QCOMPARE(m_hub->inputView(2).value(QStringLiteral("index")).toInt(), 1);

        QVERIFY(m_hub->runAction(Actions::Next, 1)); // telão: refrão
        QCOMPARE(m_hub->inputView(1).value(QStringLiteral("index")).toInt(), 1);
        QCOMPARE(m_hub->inputView(2).value(QStringLiteral("index")).toInt(), 2);
    }

    void eachChangeDrawsFramesAndSavesStateInEveryInput()
    {
        m_host->addInput(1, stateWith(1));
        m_host->addInput(2, stateWith(2));
        m_hub->syncInputs();
        m_hub->presentHymn(15);

        const QString frame = m_host->frames.value(2);
        QVERIFY(QFileInfo::exists(frame));
        QCOMPARE(QImage(frame).size(), QSize(1920, 1080));
        m_hub->runAction(Actions::Next, 2);
        QVERIFY(m_host->frames.value(2) != frame);
        QVERIFY(!QFileInfo::exists(frame)); // o quadro antigo foi apagado
        QCOMPARE(m_host->statuses.value(2), QStringLiteral("Hino 15 · 2/6"));
        for (const plugin::InputRef &ref : m_host->refs)
            QCOMPARE(ref.state.value(QStringLiteral("show")).toMap().value(QStringLiteral("hymnId")).toInt(), 15);
    }

    // As setas da janela Hinário e da aba andam pela apresentação principal como nos Slides:
    // input das setas = o primeiro dela, ‹ desabilitada no começo, › desabilitada na tela final.
    void windowArrowsWalkTheMainPresentation()
    {
        QCOMPARE(m_hub->property("mainInputId").toInt(), NoInput);
        m_host->addInput(1, stateWith(2)); // 2 linhas por tela: 6 telas com a final
        m_host->addInput(2, stateWith(1));
        m_hub->syncInputs();
        QCOMPARE(m_hub->property("mainInputId").toInt(), 1);
        QVERIFY(!m_hub->inputView(1).value(QStringLiteral("canNext")).toBool()); // sem hino
        m_hub->presentHymn(15);
        QVariantMap view = m_hub->inputView(1);
        QVERIFY(!view.value(QStringLiteral("canPrevious")).toBool());
        QVERIFY(view.value(QStringLiteral("canNext")).toBool());
        QVERIFY(!view.value(QStringLiteral("canFirst")).toBool()); // já na primeira
        while (m_hub->runAction(Actions::Next, 1)) {
        }
        view = m_hub->inputView(1);
        QCOMPARE(view.value(QStringLiteral("index")).toInt(), 5);
        QVERIFY(view.value(QStringLiteral("canPrevious")).toBool());
        QVERIFY(!view.value(QStringLiteral("canNext")).toBool());
        QVERIFY(view.value(QStringLiteral("canFirst")).toBool());
    }

    // Reiniciar (botão ao lado das setas, Home, FirstItem): volta à primeira tela do hino, e a
    // posição publicada para a barra sob os monitores volta a 1.
    void firstGoesBackToTheFirstScreen()
    {
        m_host->addInput(1, stateWith(2));
        m_hub->syncInputs();
        m_hub->presentHymn(15);
        QVERIFY(m_hub->runAction(Actions::Next, 1));
        QVERIFY(m_hub->runAction(Actions::Next, 1));
        QCOMPARE(m_hub->inputView(1).value(QStringLiteral("index")).toInt(), 2);
        QVERIFY(m_hub->runAction(Actions::First, 1));
        const QVariantMap view = m_hub->inputView(1);
        QCOMPARE(view.value(QStringLiteral("index")).toInt(), 0);
        QVERIFY(!view.value(QStringLiteral("canFirst")).toBool());
        QVERIFY(view.value(QStringLiteral("visible")).toBool());
        QCOMPARE(m_host->positions.value(1).first, 0);
    }

    // Fundo transparente é por input: o telão continua com fundo, a câmera sai vazada. Fica no
    // preset e volta ao reabrir.
    void transparentBackgroundIsPerInputAndSaved()
    {
        m_host->addInput(1, stateWith(1));
        m_host->addInput(2, stateWith(1));
        m_hub->syncInputs();
        m_hub->presentHymn(15);
        m_hub->setInputTransparent(2, true);
        QVERIFY(m_hub->inputView(2).value(QStringLiteral("transparentBackground")).toBool());
        QVERIFY(!m_hub->inputView(1).value(QStringLiteral("transparentBackground")).toBool());
        QCOMPARE(QImage(m_host->frames.value(2)).pixelColor(0, 0).alpha(), 0);
        QCOMPARE(QImage(m_host->frames.value(1)).pixelColor(0, 0).alpha(), 255);
        QVERIFY(m_host->refs.at(1).state.value(QStringLiteral("transparentBackground")).toBool());
        m_hub->syncInputs(); // preset reaberto
        QVERIFY(m_hub->inputView(2).value(QStringLiteral("transparentBackground")).toBool());
    }

    // A posição vai ao host para a barra sob o preview e o program (‹ 1 / 6 ›).
    void positionGoesToTheBarUnderTheMonitors()
    {
        m_host->addInput(1, stateWith(2));
        m_hub->syncInputs();
        QCOMPARE(m_host->positions.value(1).second, 0); // sem hino: sem barra
        m_hub->presentHymn(15);
        QCOMPARE(m_host->positions.value(1), qMakePair(0, 6));
        QVERIFY(m_hub->runAction(Actions::Next, 1));
        QCOMPARE(m_host->positions.value(1), qMakePair(1, 6));
    }

    void stopHidesAndArrowShowsAgain()
    {
        m_host->addInput(1, stateWith(1));
        m_hub->syncInputs();
        m_hub->presentHymn(15);
        QVERIFY(m_hub->runAction(Actions::Stop, 1));
        QVERIFY(!m_hub->inputView(1).value(QStringLiteral("visible")).toBool());
        QCOMPARE(m_host->statuses.value(1), QStringLiteral("Hino 15 · parado"));
        QVERIFY(m_hub->runAction(Actions::Next, 1)); // a primeira seta só mostra de novo
        QCOMPARE(m_hub->inputView(1).value(QStringLiteral("index")).toInt(), 0);
        QVERIFY(m_hub->inputView(1).value(QStringLiteral("visible")).toBool());
    }

    // Parado: a letra some e o fundo da configuração continua no quadro (lower third vazado).
    void stopKeepsTheBackground()
    {
        PresentationSetting telao = setting(3, 4, PresentationSetting::Style::Fullscreen);
        telao.hasAppearance = true;
        telao.appearance.backgroundColor = QColor(0x33, 0x66, 0x99);
        m_store->saveSettings({setting(1, 4, PresentationSetting::Style::Fullscreen),
                               setting(2, 2, PresentationSetting::Style::LowerThird), telao});
        m_host->addInput(1, stateWith(3));
        m_host->addInput(2, stateWith(2));
        m_hub->syncInputs();
        m_hub->presentHymn(15);
        QVERIFY(m_hub->runAction(Actions::Stop, 1));

        const QImage frame(m_host->frames.value(1));
        QCOMPARE(frame.size(), QSize(1920, 1080));
        QCOMPARE(frame.pixelColor(frame.rect().center()).rgb(), telao.appearance.backgroundColor.rgb());
        const QImage lower(m_host->frames.value(2));
        QCOMPARE(lower.pixelColor(lower.rect().center()).alpha(), 0);
    }

    // A configuração some da conta durante o evento: o input continua com a cópia, sem mudar no ar.
    void removedSettingKeepsTheLookOnAir()
    {
        PresentationSetting telao = setting(7, 4, PresentationSetting::Style::Fullscreen);
        telao.hasAppearance = true;
        telao.appearance.backgroundColor = QColor(0x33, 0x66, 0x99);
        m_store->saveSettings({setting(1, 4, PresentationSetting::Style::Fullscreen),
                               setting(2, 2, PresentationSetting::Style::LowerThird), telao});
        m_host->addInput(1, stateWith(7));
        m_hub->syncInputs();
        m_hub->presentHymn(15);
        QVERIFY(m_hub->runAction(Actions::Stop, 1));
        const QImage before(m_host->frames.value(1));
        QVERIFY(!m_hub->inputView(1).value(QStringLiteral("settingRemoved")).toBool());

        m_store->saveSettings({setting(1, 4, PresentationSetting::Style::Fullscreen),
                               setting(2, 2, PresentationSetting::Style::LowerThird)}); // sincronização sem a 7
        QVERIFY(m_hub->runAction(Actions::Next, 1));
        QVERIFY(m_hub->runAction(Actions::Stop, 1));

        const QImage after(m_host->frames.value(1));
        QCOMPARE(after.pixelColor(after.rect().center()).rgb(), telao.appearance.backgroundColor.rgb());
        QCOMPARE(after, before);
        const QVariantMap view = m_hub->inputView(1);
        QCOMPARE(view.value(QStringLiteral("settingId")).toInt(), 7);
        QVERIFY(view.value(QStringLiteral("settingRemoved")).toBool());
        QCOMPARE(view.value(QStringLiteral("linesPerSlide")).toInt(), 4);
    }

    // A padrão e o primeiro da lista nunca caem numa configuração removida.
    void fallbackSkipsRemovedSettings()
    {
        m_store->saveSettings({setting(2, 2, PresentationSetting::Style::LowerThird)}); // a 1 sumiu
        QCOMPARE(m_hub->settingFor(99).id, 2);
        QCOMPARE(m_hub->settingFor(1).id, 1); // id exato vale mesmo removido
    }

    void nextHymnFollowsTheQueue()
    {
        m_host->addInput(1, stateWith(1));
        m_hub->syncInputs();
        m_hub->presentHymn(15);
        m_hub->enqueue(42);
        QVERIFY(m_hub->runAction(Actions::NextHymn, 1));
        QCOMPARE(m_hub->current().value(QStringLiteral("id")).toInt(), 42);
        QVERIFY(!m_hub->runAction(Actions::NextHymn, 1)); // fim da fila
        QVERIFY(m_hub->runAction(Actions::PreviousHymn, 1));
        QCOMPARE(m_hub->current().value(QStringLiteral("id")).toInt(), 15);
    }

    void withoutInputTheActionGoesToTheOneOnAir()
    {
        m_host->addInput(1, stateWith(1));
        m_host->addInput(2, stateWith(2));
        m_hub->syncInputs();
        m_hub->presentHymn(15);
        m_host->onAir = {2};
        QVERIFY(m_hub->runAction(Actions::Next, NoInput));
        QCOMPARE(m_hub->inputView(2).value(QStringLiteral("index")).toInt(), 1);
    }

    void reopeningRestoresThePresentationFromTheInputs()
    {
        m_host->addInput(1, stateWith(1));
        m_hub->syncInputs();
        m_hub->presentHymn(42);
        m_hub->runAction(Actions::Next, 1);
        const QList<plugin::InputRef> saved = m_host->refs;

        init(); // outro 4clip abrindo o mesmo preset
        m_host->refs = saved;
        m_hub->syncInputs();
        QCOMPARE(m_hub->current().value(QStringLiteral("id")).toInt(), 42);
        QCOMPARE(m_hub->inputView(1).value(QStringLiteral("index")).toInt(), 1);
    }

    void firstHymnFromTheAddFormIsPresented()
    {
        m_host->addInput(1, {{QStringLiteral("setting"), 1}, {QStringLiteral("firstHymn"), 42}});
        m_hub->syncInputs();
        QCOMPARE(m_hub->current().value(QStringLiteral("id")).toInt(), 42);
        QVERIFY(!m_host->refs.first().state.contains(QStringLiteral("firstHymn")));
    }

    // A estrofe escolhida no "Adicionar input" (verse 2 = 2ª estrofe, depois do coro).
    void firstVerseIsAppliedWhenTheInputIsAdded()
    {
        m_host->addInput(1, {{QStringLiteral("setting"), 1}, {QStringLiteral("firstHymn"), 42},
                             {QStringLiteral("firstVerse"), 2}});
        m_hub->syncInputs();
        QCOMPARE(m_hub->current().value(QStringLiteral("id")).toInt(), 42);
        QVERIFY(m_hub->current().value(QStringLiteral("visible")).toBool());
        const Presentation show = m_hub->presentation(InputBinding::MainPresentation);
        QCOMPARE(show.verse(), 2);
        QCOMPARE(show.offset(), 0);
        QVERIFY(show.queue().contains(42));
        const QVariantMap state = m_host->refs.first().state;
        QVERIFY(!state.contains(QStringLiteral("firstHymn")));
        QVERIFY(!state.contains(QStringLiteral("firstVerse")));
    }

    void missingSettingFallsBackToTheDefault()
    {
        m_host->addInput(1, stateWith(99));
        m_hub->syncInputs();
        QCOMPARE(m_hub->inputView(1).value(QStringLiteral("settingId")).toInt(), 1);
    }

    // hymn.changed: uma vez por troca de hino ou de estrofe, nunca ao redesenhar nem ao abrir.
    void hymnChangedOncePerStanza()
    {
        m_host->addInput(1, stateWith(1)); // 4 linhas por tela
        m_host->addInput(2, stateWith(2)); // 2 linhas por tela
        m_hub->syncInputs();
        QVERIFY(m_host->events.isEmpty());

        m_hub->presentHymn(15);
        QCOMPARE(m_host->events.size(), 1);
        QCOMPARE(m_host->events.constFirst().first, HymnEvents::HymnChanged);
        const QVariantMap data = m_host->events.constFirst().second;
        QCOMPARE(data.value(QStringLiteral("number")).toInt(), 15);
        QCOMPARE(data.value(QStringLiteral("title")).toString(), QStringLiteral("Hino de teste"));
        QCOMPARE(data.value(QStringLiteral("stanza")).toInt(), 1);
        QCOMPARE(data.value(QStringLiteral("stanzas")).toInt(), 2);
        QCOMPARE(data.value(QStringLiteral("text")).toString(), QStringLiteral("a1"));
        QVERIFY(data.contains(QStringLiteral("hymnal")));

        QVERIFY(m_hub->runAction(Actions::Next, 2)); // câmera: a3/a4, mesma estrofe
        m_hub->redrawAll();
        QVERIFY(m_hub->runAction(Actions::Stop, 1));
        QVERIFY(m_hub->runAction(Actions::Present, 1));
        QCOMPARE(m_host->events.size(), 1);

        QVERIFY(m_hub->runAction(Actions::Next, 1)); // telão: refrão
        QCOMPARE(m_host->events.size(), 2);
        QVERIFY(m_host->events.last().second.value(QStringLiteral("chorus")).toBool());
        QCOMPARE(m_host->events.last().second.value(QStringLiteral("stanza")).toInt(), 1);
    }

    // Telão na "main" e retorno em outra apresentação: cada hymn.changed diz de qual veio.
    void hymnChangedNamesThePresentation()
    {
        m_host->addInput(1, stateWith(1));
        m_host->addInput(2, {{QStringLiteral("setting"), 2}, {QStringLiteral("presentation"), QStringLiteral("back")},
                             {QStringLiteral("firstHymn"), 42}});
        m_hub->syncInputs();
        m_host->events.clear();

        m_hub->presentHymn(15); // vai para a "main"
        QVERIFY(m_hub->runAction(Actions::Next, 2)); // retorno: hino 42, 2ª tela
        QVERIFY(m_hub->runAction(Actions::Next, 2)); // retorno: refrão
        QCOMPARE(m_host->events.size(), 2);
        QCOMPARE(m_host->events.at(0).second.value(QStringLiteral("presentation")).toString(), QStringLiteral("main"));
        QCOMPARE(m_host->events.at(0).second.value(QStringLiteral("number")).toInt(), 15);
        QCOMPARE(m_host->events.at(1).second.value(QStringLiteral("presentation")).toString(), QStringLiteral("back"));
        QCOMPARE(m_host->events.at(1).second.value(QStringLiteral("number")).toInt(), 42);
    }

    void hymnChangedWhenTheHymnChangesButNotOnTheEndSlide()
    {
        m_host->addInput(1, stateWith(1));
        m_hub->syncInputs();
        m_hub->presentHymn(15);
        m_hub->enqueue(42);
        QVERIFY(m_hub->runAction(Actions::NextHymn, 1));
        QCOMPARE(m_host->events.size(), 2);
        QCOMPARE(m_host->events.last().second.value(QStringLiteral("number")).toInt(), 42);

        QVERIFY(m_hub->runAction(Actions::Next, 1)); // refrão
        QVERIFY(m_hub->runAction(Actions::Next, 1)); // 2ª estrofe
        QVERIFY(m_hub->runAction(Actions::Next, 1)); // tela final, vazia
        QCOMPARE(m_host->events.size(), 4);
        QCOMPARE(m_host->events.last().second.value(QStringLiteral("stanza")).toInt(), 2);
    }

    void openingAPresetDoesNotPublish()
    {
        m_host->addInput(1, stateWith(1));
        m_hub->syncInputs();
        m_hub->presentHymn(42);
        m_hub->runAction(Actions::Next, 1);
        const QList<plugin::InputRef> saved = m_host->refs;

        init(); // outro 4clip abrindo o mesmo preset
        m_host->refs = saved;
        m_hub->syncInputs();
        m_host->addInput(2, stateWith(2)); // um input novo também não é troca
        m_hub->syncInputs();
        QVERIFY(m_host->events.isEmpty());
        QVERIFY(m_hub->runAction(Actions::Next, 1));
        QCOMPARE(m_host->events.size(), 1);
    }

    void manifestDeclaresHymnChanged()
    {
        const plugin::Manifest manifest = MeuHinarioPlugin().manifest();
        QCOMPARE(manifest.events.size(), 1);
        QCOMPARE(manifest.events.constFirst().name, HymnEvents::HymnChanged);
        QCOMPARE(manifest.events.constFirst().group, QStringLiteral("church"));
        QCOMPARE(manifest.events.constFirst().example.value(QStringLiteral("stanzas")).toInt(), 4);
        QCOMPARE(manifest.events.constFirst().example.value(QStringLiteral("presentation")).toString(), QStringLiteral("main"));
    }

    void openWindowToggles()
    {
        QVERIFY(m_hub->runAction(Actions::OpenWindow, NoInput));
        QVERIFY(m_hub->windowOpen());
        QVERIFY(m_hub->runAction(Actions::OpenWindow, NoInput));
        QVERIFY(!m_hub->windowOpen());
    }

private:
    NoTransport m_transport;
    std::unique_ptr<FakeHost> m_host;
    std::unique_ptr<LibraryStore> m_store;
    std::unique_ptr<MeuHinarioClient> m_client;
    std::unique_ptr<HymnSource> m_source;
    std::unique_ptr<PresentationHub> m_hub;
};

QTEST_MAIN(TestHub)
#include "tst_mh_hub.moc"
