#include "FakeHost.h"

#include "Actions.h"
#include "ApiSamples.h"
#include "FakeTransport.h"
#include "OutputAliases.h"
#include "HymnDraftPreview.h"
#include "HymnDraftStanzas.h"
#include "LibraryStore.h"
#include "MeuHinarioClient.h"
#include "MeuHinarioPlugin.h"
#include "PresentationHub.h"

#include <QFileInfo>
#include <QImage>
#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using namespace fourclip::meuhinario;
using fourclip::plugincommon::FakeTransport;
using fourclip::plugincommon::test::FakeHost;

namespace {

Hymn hymn(int id)
{
    Hymn value;
    value.id = id;
    value.number = id;
    value.name = QStringLiteral("Hino %1").arg(id);
    value.hymnalId = 1;
    value.lyric = QStringLiteral("%1 a1\na2\na3\na4\n\n*c1\n*c2\n\nb1\nb2\nb3\nb4").arg(id);
    return value;
}

PresentationSetting setting(int id, int lines)
{
    PresentationSetting value;
    value.id = id;
    value.name = QStringLiteral("Config %1").arg(id);
    value.linesPerSlide = lines;
    value.isDefault = id == 1;
    return value;
}

plugin::Draft draft(int id, const QVariantMap &state)
{
    return {id, MeuHinarioPlugin::HymnalType, state};
}

} // namespace

// Prévia do "Adicionar input" do Hinário: o quadro que o input mostraria, sem efeito nenhum nas
// apresentações, nos inputs nem na fila.
class TestHymnDraft : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        m_host = std::make_unique<FakeHost>();
        m_store = std::make_unique<LibraryStore>(m_host->storagePath() + QStringLiteral("/library"));
        m_store->upsertHymn(hymn(15));
        m_store->upsertHymn(hymn(42));
        m_store->saveSettings({setting(1, 4), setting(2, 2)});
        m_transport = std::make_unique<FakeTransport>();
        m_client = std::make_unique<MeuHinarioClient>(m_transport.get());
        m_source = std::make_unique<HymnSource>(m_client.get(), m_store.get());
        m_hub = std::make_unique<PresentationHub>(m_host.get(), m_source.get(), m_store.get(),
                                                  m_host->storagePath() + QStringLiteral("/frames"));
        m_stanzas = std::make_unique<HymnDraftStanzas>();
        m_draft = std::make_unique<HymnDraftPreview>(m_host.get(), m_hub.get(), m_source.get(), m_stanzas.get(),
                                                     m_host->storagePath() + QStringLiteral("/draft-frames"));
    }

    void cleanup()
    {
        m_draft.reset();
        m_stanzas.reset();
        m_hub.reset();
        m_source.reset();
        m_client.reset();
        m_transport.reset();
    }

    void mainPresentationShowsItsCurrentScreen()
    {
        presentOnInput(15);
        m_draft->show(draft(7, {}));

        QCOMPARE(m_host->draftFrames.size(), 1);
        QCOMPARE(m_host->draftFrames.last().first, 7);
        const QString frame = m_host->draftFrames.last().second;
        QVERIFY(QFileInfo::exists(frame));
        QCOMPARE(QImage(frame).size(), QSize(1920, 1080));
        QVERIFY(!m_host->frames.values().contains(frame)); // nunca o quadro de um input
    }

    // A prévia sai igual ao input no ar: no tamanho do projeto (o motor estica o PNG no canvas, e
    // o quadro de 1920×1080 fixo saía deformado num projeto de outra proporção) e com o fundo
    // transparente do input.
    void draftIsDrawnLikeTheInputOnAir()
    {
        m_host->projectFrame = QSize(1440, 1080);
        const QVariantMap state{{QStringLiteral("setting"), 1}, {QStringLiteral("transparentBackground"), true}};
        m_host->addInput(1, state);
        m_hub->syncInputs();
        m_hub->presentHymn(15);

        m_draft->show(draft(1, state));

        QCOMPARE(m_host->draftFrames.size(), 1);
        const QImage onAir(m_host->frames.value(1));
        const QImage preview(m_host->draftFrames.last().second);
        QCOMPARE(onAir.size(), QSize(1440, 1080));
        QCOMPARE(preview.size(), onAir.size());
        QCOMPARE(preview, onAir);
    }

    // Mudou a resolução com o diálogo aberto: o hub redesenha e a prévia vem no tamanho novo.
    void draftFollowsTheProjectResolution()
    {
        presentOnInput(15);
        m_draft->show(draft(1, {}));
        QCOMPARE(QImage(m_host->draftFrames.last().second).size(), QSize(1920, 1080));

        m_host->projectFrame = QSize(1280, 720);
        m_hub->redrawAll();
        QCOMPARE(m_host->draftFrames.size(), 2);
        QCOMPARE(QImage(m_host->draftFrames.last().second).size(), QSize(1280, 720));
    }

    void firstHymnIsDrawnWithoutTouchingQueueOrInputs()
    {
        presentOnInput(15);
        const QList<plugin::InputRef> before = m_host->refs;
        const QVariantList queue = m_hub->queue();
        const QString inputFrame = m_host->frames.value(1);
        const int events = m_host->events.size();

        m_draft->show(draft(1, {{QStringLiteral("firstHymn"), 42}, {QStringLiteral("setting"), 2}}));

        QCOMPARE(m_host->draftFrames.size(), 1);
        // A primeira tela do hino 42 na configuração 2 (2 linhas), com a letra visível.
        QCOMPARE(QImage(m_host->draftFrames.last().second), expectedFirstScreen(42, 2));
        QVERIFY(QImage(m_host->draftFrames.last().second) != QImage(inputFrame));
        QCOMPARE(m_hub->current().value(QStringLiteral("id")).toInt(), 15); // nada foi ao ar
        QCOMPARE(m_hub->queue(), queue);
        QCOMPARE(m_host->refs.first().state, before.first().state);
        QCOMPARE(m_host->frames.value(1), inputFrame);
        QCOMPARE(m_host->events.size(), events);

        m_draft->show(draft(2, {{QStringLiteral("firstHymn"), 42}, {QStringLiteral("setting"), 1}}));
        QCOMPARE(QImage(m_host->draftFrames.last().second), expectedFirstScreen(42, 1));
    }

    // Com primeiro hino, o quadro só depende dele e da configuração: os passos da apresentação
    // no ar não o refazem; a configuração mudada na conta, sim.
    void firstHymnIgnoresStepsButFollowsTheSetting()
    {
        presentOnInput(15);
        m_draft->show(draft(1, {{QStringLiteral("firstHymn"), 42}, {QStringLiteral("setting"), 2}}));
        QCOMPARE(m_host->draftFrames.size(), 1);

        QVERIFY(m_hub->runAction(Actions::Next, 1));
        QVERIFY(m_hub->runAction(Actions::Next, 1));
        QCOMPARE(m_host->draftFrames.size(), 1);

        m_store->saveSettings({setting(1, 4), setting(2, 3)});
        m_hub->redrawAll();
        QCOMPARE(m_host->draftFrames.size(), 2);
        QCOMPARE(QImage(m_host->draftFrames.last().second), expectedFirstScreen(42, 2));
        QVERIFY(m_transport->requests.isEmpty());
    }

    void newPresentationWithoutHymnHasNothingToShow()
    {
        presentOnInput(15);
        m_draft->show(draft(3, {{QStringLiteral("presentation"), QStringLiteral("p-1")}}));
        QCOMPARE(m_host->draftFrames.size(), 1);
        QCOMPARE(m_host->draftFrames.last(), (QPair<int, QString>(3, QString())));
    }

    void withoutAnyHymnThereIsNothingToShow()
    {
        m_draft->show(draft(4, {}));
        QCOMPARE(m_host->draftFrames.last(), (QPair<int, QString>(4, QString())));
    }

    // Sem internet (ou hino apagado): nada a mostrar, e nenhuma letra inventada.
    void hymnOutsideTheCacheWithoutNetworkHasNothingToShow()
    {
        m_draft->show(draft(5, {{QStringLiteral("firstHymn"), 99}}));
        QTRY_COMPARE(m_host->draftFrames.size(), 1);
        QCOMPARE(m_host->draftFrames.last(), (QPair<int, QString>(5, QString())));
        QCOMPARE(m_transport->requests.size(), 1);
        QVERIFY(!m_store->hymn(99));
    }

    // Hino fora do cache vem da rede (e fica no cache, como ao abrir um hino na busca), uma vez.
    void hymnOutsideTheCacheIsFetchedOnce()
    {
        m_transport->replyJson(QStringLiteral("GET /api/v1/hymns/99"), 200,
                              {{QStringLiteral("data"), samples::hymnJson(99, 99, 1, QStringLiteral("Novo"))}});
        presentOnInput(15);
        m_draft->show(draft(6, {{QStringLiteral("firstHymn"), 99}}));
        QTRY_COMPARE(m_host->draftFrames.size(), 1);
        QCOMPARE(m_host->draftFrames.last().first, 6);
        QVERIFY(QFileInfo::exists(m_host->draftFrames.last().second));
        QVERIFY(m_store->hymn(99));

        QVERIFY(m_hub->runAction(Actions::Next, 1));
        QTest::qWait(20);
        QCOMPARE(m_transport->requests.size(), 1);
        QCOMPARE(m_host->draftFrames.size(), 1);
    }

    // Resposta que chega depois de o rascunho mudar não vale para o novo.
    void lateHymnOfAnOldDraftIsIgnored()
    {
        m_draft->show(draft(7, {{QStringLiteral("firstHymn"), 99}}));
        m_draft->show(draft(8, {}));
        QCOMPARE(m_host->draftFrames.last(), (QPair<int, QString>(8, QString())));
        QTest::qWait(20);
        QCOMPARE(m_host->draftFrames.size(), 1);
    }

    void followsTheMainPresentationUntilCleared()
    {
        presentOnInput(15);
        m_draft->show(draft(2, {}));
        const QString first = m_host->draftFrames.last().second;

        QVERIFY(m_hub->runAction(Actions::Next, 1));
        QCOMPARE(m_host->draftFrames.size(), 2);
        QCOMPARE(m_host->draftFrames.last().first, 2);
        QVERIFY(m_host->draftFrames.last().second != first);
        QVERIFY(!QFileInfo::exists(first)); // o anterior foi apagado

        m_draft->clear();
        QVERIFY(m_hub->runAction(Actions::Next, 1));
        QCOMPARE(m_host->draftFrames.size(), 2);
    }

    // Passo de outra apresentação (ou qualquer aviso do hub que não muda o quadro) não regrava o
    // PNG nem manda um quadro novo ao host.
    void stepOfAnotherPresentationKeepsTheFrame()
    {
        presentOnInput(15);
        const QString other = QStringLiteral("p-2");
        m_host->addInput(2, {{QStringLiteral("setting"), 1}, {QStringLiteral("presentation"), other}});
        m_hub->syncInputs();
        m_hub->presentHymnIn(other, 42);
        m_draft->show(draft(1, {}));
        QCOMPARE(m_host->draftFrames.size(), 1);

        QVERIFY(m_hub->runAction(Actions::Next, 2));
        QVERIFY(m_hub->runAction(Actions::Next, 2));
        m_hub->redrawAll();
        QVERIFY(m_hub->presentation(other).verse() > 0); // a outra andou de fato
        QCOMPARE(m_host->draftFrames.size(), 1);

        QVERIFY(m_hub->runAction(Actions::Next, 1)); // a principal andou: quadro novo
        QCOMPARE(m_host->draftFrames.size(), 2);
    }

    // Sem nada a mostrar, os avisos do hub também não repetem o quadro vazio.
    void nothingToShowIsSentOnce()
    {
        presentOnInput(15);
        m_draft->show(draft(3, {{QStringLiteral("presentation"), QStringLiteral("p-1")}}));
        QVERIFY(m_hub->runAction(Actions::Next, 1));
        m_hub->redrawAll();
        QCOMPARE(m_host->draftFrames.size(), 1);
    }

    // O primeiro hino que não veio (sem internet) é buscado de novo quando a biblioteca muda
    // (a conta sincronizou), uma busca por vez.
    void failedFirstHymnIsFetchedAgainWhenTheLibraryChanges()
    {
        m_draft->show(draft(5, {{QStringLiteral("firstHymn"), 99}}));
        QTRY_COMPARE(m_host->draftFrames.size(), 1);
        QCOMPARE(m_host->draftFrames.last().second, QString());

        m_transport->replyJson(QStringLiteral("GET /api/v1/hymns/99"), 200,
                              {{QStringLiteral("data"), samples::hymnJson(99, 99, 1, QStringLiteral("Novo"))}});
        m_draft->libraryChanged();
        m_draft->libraryChanged(); // com a busca em andamento, nenhum pedido a mais
        QTRY_COMPARE(m_host->draftFrames.size(), 2);
        QCOMPARE(m_transport->requests.size(), 2);
        QCOMPARE(m_host->draftFrames.last().first, 5);
        QVERIFY(QFileInfo::exists(m_host->draftFrames.last().second));

        m_draft->libraryChanged(); // o hino já veio: nada a buscar
        QTest::qWait(20);
        QCOMPARE(m_transport->requests.size(), 2);
    }

    // hymn(42): verse 0 = 1ª estrofe, 1 = coro, 2 = 2ª estrofe, 3 = tela final.
    void firstVerseStartsAtThatStanza()
    {
        presentOnInput(15);
        const QVariantList queue = m_hub->queue();
        m_draft->show(draft(1, {{QStringLiteral("firstHymn"), 42}, {QStringLiteral("setting"), 2},
                                {QStringLiteral("firstVerse"), 2}}));

        QCOMPARE(m_host->draftFrames.size(), 1);
        QCOMPARE(QImage(m_host->draftFrames.last().second), expectedScreen(42, 2, 2));
        QVERIFY(QImage(m_host->draftFrames.last().second) != expectedFirstScreen(42, 2));
        QCOMPARE(m_hub->current().value(QStringLiteral("id")).toInt(), 15); // nada foi ao ar
        QCOMPARE(m_hub->presentation(InputBinding::MainPresentation).verse(), 0);
        QCOMPARE(m_hub->queue(), queue);
    }

    void invalidFirstVerseFallsBackToFirstScreen()
    {
        int id = 0;
        for (int invalid : {3, 9, -1}) { // 3 é a tela final
            m_draft->show(draft(++id, {{QStringLiteral("firstHymn"), 42}, {QStringLiteral("setting"), 2},
                                       {QStringLiteral("firstVerse"), invalid}}));
            QCOMPARE(m_host->draftFrames.last().first, id);
            QCOMPARE(QImage(m_host->draftFrames.last().second), expectedFirstScreen(42, 2));
            QCOMPARE(m_stanzas->previousVerse(), -1); // as setas partem da primeira tela
            QCOMPARE(m_stanzas->nextVerse(), 1);
        }
    }

    // Cada clique numa estrofe ou seta gera rascunho novo com o mesmo hino: só o quadro muda.
    void sameFirstHymnIsNotFetchedAgainWhenTheVerseChanges()
    {
        m_transport->replyJson(QStringLiteral("GET /api/v1/hymns/99"), 200,
                              {{QStringLiteral("data"), samples::hymnJson(99, 99, 1, QStringLiteral("Novo"))}});
        m_draft->show(draft(6, {{QStringLiteral("firstHymn"), 99}}));
        m_draft->show(draft(7, {{QStringLiteral("firstHymn"), 99}, {QStringLiteral("firstVerse"), 1}}));
        QTRY_COMPARE(m_host->draftFrames.size(), 1); // a busca em andamento responde ao rascunho 7
        QCOMPARE(m_host->draftFrames.last().first, 7);
        QCOMPARE(m_stanzas->nextVerse(), -1); // está no coro, a última estrofe

        m_draft->show(draft(8, {{QStringLiteral("firstHymn"), 99}, {QStringLiteral("firstVerse"), 0}}));
        QCOMPARE(m_host->draftFrames.size(), 2);
        QCOMPARE(m_host->draftFrames.last().first, 8);
        QVERIFY(QFileInfo::exists(m_host->draftFrames.last().second));
        QTest::qWait(20);
        QCOMPARE(m_transport->requests.size(), 1);
    }

    void stanzasFollowTheDraft()
    {
        presentOnInput(15);
        QSignalSpy changed(m_stanzas.get(), &HymnDraftStanzas::changed);
        m_draft->show(draft(1, {{QStringLiteral("firstHymn"), 42}}));
        QCOMPARE(changed.size(), 1);
        QCOMPARE(m_stanzas->hymnTitle(), QStringLiteral("Hino 42 · ESTROFES"));
        const QVariantList stanzas = m_stanzas->stanzas();
        QCOMPARE(stanzas.size(), 3);
        QCOMPARE(stanzas.at(1).toMap().value(QStringLiteral("verse")).toInt(), 1);
        QVERIFY(stanzas.at(1).toMap().value(QStringLiteral("chorus")).toBool());
        QVERIFY(stanzas.at(0).toMap().value(QStringLiteral("current")).toBool());
        QVERIFY(!stanzas.at(2).toMap().value(QStringLiteral("current")).toBool());
        QCOMPARE(m_stanzas->previousVerse(), -1);
        QCOMPARE(m_stanzas->nextVerse(), 1);
        QCOMPARE(m_stanzas->firstVerse(), -1); // já na primeira: Reiniciar desabilitado
        QCOMPARE(m_stanzas->position(), QStringLiteral("1ª estrofe de 2 · com coro"));

        m_draft->show(draft(2, {{QStringLiteral("firstHymn"), 42}, {QStringLiteral("firstVerse"), 2}}));
        QCOMPARE(changed.size(), 2);
        QVERIFY(m_stanzas->stanzas().at(2).toMap().value(QStringLiteral("current")).toBool());
        QCOMPARE(m_stanzas->previousVerse(), 1);
        QCOMPARE(m_stanzas->nextVerse(), -1);
        QCOMPARE(m_stanzas->firstVerse(), 0);
        QCOMPARE(m_stanzas->position(), QStringLiteral("2ª estrofe de 2 · com coro"));

        QVERIFY(m_hub->runAction(Actions::Next, 1)); // o hub avisa, as estrofes não mudam
        m_draft->show(draft(3, {{QStringLiteral("firstHymn"), 42}, {QStringLiteral("firstVerse"), 2},
                                {QStringLiteral("setting"), 2}}));
        QCOMPARE(changed.size(), 2);

        m_draft->show(draft(4, {{QStringLiteral("firstHymn"), 42}, {QStringLiteral("firstVerse"), 1}}));
        QCOMPARE(m_stanzas->position(), QStringLiteral("Coro"));

        m_draft->show(draft(5, {}));
        QCOMPARE(changed.size(), 4);
        QVERIFY(m_stanzas->stanzas().isEmpty());
        QVERIFY(m_stanzas->hymnTitle().isEmpty());
        QVERIFY(m_stanzas->position().isEmpty());
        QCOMPARE(m_stanzas->previousVerse(), -1);
        QCOMPARE(m_stanzas->nextVerse(), -1);
    }

    // O plugin oferece a prévia só para o Hinário e só ativo.
    void pluginOffersThePreviewForTheHymnalType()
    {
        qputenv("FOURCLIP_MEUHINARIO_URL", "http://127.0.0.1:9"); // nenhum pedido sai da máquina
        FakeHost host;
        MeuHinarioPlugin plugin;
        QVERIFY(!plugin.showDraft(draft(1, {})));
        plugin.activate(host);
        QVERIFY(host.types.first().draftPreview);
        QVERIFY(!host.types.first().draftControlsQml.isEmpty()); // setas de estrofe
        QVERIFY(!plugin.showDraft({1, QStringLiteral("other"), {}}));
        QVERIFY(plugin.showDraft(draft(1, {})));
        QCOMPARE(host.draftFrames.last(), (QPair<int, QString>(1, QString()))); // sem input Hinário
        plugin.clearDraft();
        plugin.deactivate();
        QVERIFY(!plugin.showDraft(draft(2, {})));
    }

private:
    QImage expectedFirstScreen(int hymnId, int settingId) const { return expectedScreen(hymnId, settingId, 0); }

    QImage expectedScreen(int hymnId, int settingId, int verse) const
    {
        Presentation show;
        show.startHymnAt(hymn(hymnId), verse);
        const PresentationSetting chosen = m_hub->settingFor(settingId);
        FrameWriter writer(m_host->storagePath() + QStringLiteral("/expected"));
        return QImage(writer.write(0, chosen, show.currentSlide(chosen.linesPerSlide), RenderOptions()));
    }

    void presentOnInput(int hymnId)
    {
        m_host->addInput(1, {{QStringLiteral("setting"), 1}});
        m_hub->syncInputs();
        m_hub->presentHymn(hymnId);
    }

    std::unique_ptr<FakeTransport> m_transport; // sem resposta enfileirada: "sem internet"
    std::unique_ptr<FakeHost> m_host;
    std::unique_ptr<LibraryStore> m_store;
    std::unique_ptr<MeuHinarioClient> m_client;
    std::unique_ptr<HymnSource> m_source;
    std::unique_ptr<PresentationHub> m_hub;
    std::unique_ptr<HymnDraftStanzas> m_stanzas;
    std::unique_ptr<HymnDraftPreview> m_draft;
};

QTEST_MAIN(TestHymnDraft)
#include "tst_mh_draft.moc"
