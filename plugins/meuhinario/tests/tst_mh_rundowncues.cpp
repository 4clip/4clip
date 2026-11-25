#include "FakeHost.h"

#include "Actions.h"
#include "HymnRundownCues.h"
#include "LibraryStore.h"
#include "MeuHinarioClient.h"
#include "MeuHinarioPlugin.h"
#include "PresentationHub.h"

#include <QTest>

#include <algorithm>

using namespace fourclip;
using namespace fourclip::meuhinario;
using fourclip::plugincommon::test::FakeHost;

namespace {

// Sem rede: nenhum pedido sai (hino fora do cache nunca chega).
class NoTransport final : public ApiTransport
{
public:
    void send(const ApiRequest &, const QObject *, TransportCallback) override {}
};

// Estrofe, refrão, estrofe (verse 0, 1 e 2), como no tst_mh_hub.
Hymn hymn(int id, int number, const QString &name)
{
    Hymn value;
    value.id = id;
    value.number = number;
    value.name = name;
    value.hymnalId = 1;
    value.hymnalName = QStringLiteral("Harpa Cristã");
    value.lyric = QStringLiteral("a1\na2\na3\na4\n\n*c1\n*c2\n\nb1\nb2\nb3\nb4");
    return value;
}

QVariantMap hymnParam(int hymnId)
{
    return {{Actions::HymnParam, hymnId}};
}

const QString Stream = QStringLiteral("stream");
constexpr int MissingHymn = 999; // na fila, mas fora do cache deste computador

} // namespace

// Hinos da fila como itens da Programação do 4clip: ofertas (consulta) e o pedido (ação Cue).
class TestRundownCues : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        m_host = std::make_unique<FakeHost>();
        m_store = std::make_unique<LibraryStore>(m_host->storagePath() + QStringLiteral("/library"));
        m_store->upsertHymn(hymn(15, 15, QStringLiteral("Castelo forte")));
        m_store->upsertHymn(hymn(42, 42, QStringLiteral("Grandioso és tu")));
        m_client = std::make_unique<MeuHinarioClient>(&m_transport);
        m_source = std::make_unique<HymnSource>(m_client.get(), m_store.get());
        m_hub = std::make_unique<PresentationHub>(m_host.get(), m_source.get(), m_store.get(),
                                                  m_host->storagePath() + QStringLiteral("/frames"));
        m_cues = std::make_unique<HymnRundownCues>(m_hub.get(), m_store.get());
        m_host->addInput(1, {{QStringLiteral("setting"), 0}});
        m_host->addInput(2, {{QStringLiteral("setting"), 0}, {QStringLiteral("presentation"), Stream}});
        m_hub->syncInputs();
    }

    void offersFollowTheQueueOfTheInputPresentation()
    {
        m_hub->enqueueIn(m_hub->presentationOf(1), 42);
        m_hub->enqueueIn(m_hub->presentationOf(1), 15);
        m_hub->enqueueIn(Stream, 15);

        const QVariantList cues = offers(1);
        QCOMPARE(cues.size(), 2);
        const QVariantMap first = cues.at(0).toMap();
        QCOMPARE(first.value(QStringLiteral("key")).toString(), QStringLiteral("hymn:42"));
        QCOMPARE(first.value(QStringLiteral("label")).toString(), QStringLiteral("Hino 42 · Grandioso és tu"));
        QCOMPARE(first.value(QStringLiteral("action")).toString(), Actions::Cue);
        QCOMPARE(first.value(QStringLiteral("params")).toMap().value(Actions::HymnParam).toInt(), 42);
        QCOMPARE(cues.at(1).toMap().value(QStringLiteral("key")).toString(), QStringLiteral("hymn:15"));

        // O input 2 mostra outra apresentação: só a fila dela.
        const QVariantList other = offers(2);
        QCOMPARE(other.size(), 1);
        QCOMPARE(other.at(0).toMap().value(QStringLiteral("key")).toString(), QStringLiteral("hymn:15"));
    }

    void offersSkipHymnsOutsideTheCache()
    {
        m_hub->enqueueIn(m_hub->presentationOf(1), MissingHymn);
        m_hub->enqueueIn(m_hub->presentationOf(1), 15);
        const QVariantList cues = offers(1);
        QCOMPARE(cues.size(), 1);
        QCOMPARE(cues.at(0).toMap().value(QStringLiteral("key")).toString(), QStringLiteral("hymn:15"));
        QVERIFY(offers(77).isEmpty()); // input que não é do plugin
    }

    void runOpensTheHymnVisible()
    {
        QVERIFY(m_cues->run(1, hymnParam(42)));
        const QVariantMap view = m_hub->inputView(1);
        QCOMPARE(view.value(QStringLiteral("hymn")).toMap().value(QStringLiteral("id")).toInt(), 42);
        QVERIFY(view.value(QStringLiteral("visible")).toBool());
        QCOMPARE(view.value(QStringLiteral("index")).toInt(), 0);
        QVERIFY(m_hub->inputView(2).value(QStringLiteral("hymn")).toMap().isEmpty()); // outra apresentação
    }

    // Mesmo hino já aberto: não volta para a primeira tela no meio do hino.
    void runSameHymnKeepsThePosition()
    {
        QVERIFY(m_cues->run(1, hymnParam(15)));
        QVERIFY(m_hub->runAction(Actions::Next, 1));
        const int index = m_hub->inputView(1).value(QStringLiteral("index")).toInt();
        QVERIFY(index > 0);
        QVERIFY(m_cues->run(1, hymnParam(15)));
        QCOMPARE(m_hub->inputView(1).value(QStringLiteral("index")).toInt(), index);
    }

    // O roteiro repete o hino depois de ■ (letra oculta): o take não leva só o fundo ao ar.
    void runSameHymnStoppedStartsVisible()
    {
        QVERIFY(m_cues->run(1, hymnParam(15)));
        QVERIFY(m_hub->runAction(Actions::Next, 1));
        QVERIFY(m_hub->runAction(Actions::Stop, 1));
        QVERIFY(m_cues->run(1, hymnParam(15)));
        const QVariantMap view = m_hub->inputView(1);
        QVERIFY(view.value(QStringLiteral("visible")).toBool());
        QCOMPARE(view.value(QStringLiteral("index")).toInt(), 0);
    }

    // Parou na tela final (vazia): a repetição recomeça do começo.
    void runSameHymnAtTheEndStartsOver()
    {
        QVERIFY(m_cues->run(1, hymnParam(15)));
        while (m_hub->runAction(Actions::Next, 1)) {
        }
        const QVariantMap end = m_hub->inputView(1);
        QCOMPARE(end.value(QStringLiteral("index")).toInt(), end.value(QStringLiteral("count")).toInt() - 1);
        QVERIFY(m_cues->run(1, hymnParam(15)));
        QCOMPARE(m_hub->inputView(1).value(QStringLiteral("index")).toInt(), 0);
    }

    void runHymnOutsideCacheIsRefused()
    {
        QVERIFY(!m_cues->run(1, hymnParam(MissingHymn)));
        QVERIFY(!m_cues->run(1, hymnParam(0)));
        QVERIFY(!m_cues->run(1, {}));
        QVERIFY(m_hub->inputView(1).value(QStringLiteral("hymn")).toMap().isEmpty());
    }

    void runOnUnknownInputIsRefused()
    {
        QVERIFY(!m_cues->run(77, hymnParam(15)));
        QVERIFY(!m_cues->run(NoInput, hymnParam(15)));
    }

    // Pelo plugin: o tipo declara a consulta, a ação Cue fica fora da API e as duas respondem.
    void pluginAnswersTheQueryAndTheAction()
    {
        qputenv("FOURCLIP_MEUHINARIO_URL", "http://127.0.0.1:9"); // nenhum pedido sai da máquina
        FakeHost host;
        LibraryStore(host.storagePath() + QStringLiteral("/library")).upsertHymn(hymn(15, 15, QStringLiteral("Castelo forte")));
        MeuHinarioPlugin plugin;
        plugin.activate(host);
        QVERIFY(!host.types.isEmpty());
        QCOMPARE(host.types.constLast().rundownCuesQuery, Actions::RundownCuesQuery);
        const auto cueAction = std::find_if(host.actions.cbegin(), host.actions.cend(),
                                            [](const plugin::Action &action) { return action.id == Actions::Cue; });
        QVERIFY(cueAction != host.actions.cend());
        QVERIFY(!cueAction->remote);
        QCOMPARE(cueAction->parameters, QStringList{Actions::HymnParam});

        host.addInput(1, {{QStringLiteral("setting"), 0}});
        plugin.inputsChanged();
        QVERIFY(plugin.runActionWith(Actions::QueueAdd, 1, {{Actions::NumberParam, QStringLiteral("15")}}));
        const std::optional<QVariantMap> answer =
            plugin.query(Actions::RundownCuesQuery, {{Actions::InputParam, 1}});
        QVERIFY(answer);
        QCOMPARE(answer->value(QStringLiteral("cues")).toList().size(), 1);
        QVERIFY(plugin.runActionWith(Actions::Cue, 1, hymnParam(15)));
        QVERIFY(!plugin.runActionWith(Actions::Cue, 1, hymnParam(MissingHymn)));

        plugin.deactivate();
        QVERIFY(!plugin.query(Actions::RundownCuesQuery, {{Actions::InputParam, 1}}));
        QVERIFY(!plugin.runActionWith(Actions::Cue, 1, hymnParam(15)));
    }

private:
    QVariantList offers(InputId input) const
    {
        return m_cues->offers(input).value(QStringLiteral("cues")).toList();
    }

    NoTransport m_transport;
    std::unique_ptr<FakeHost> m_host;
    std::unique_ptr<LibraryStore> m_store;
    std::unique_ptr<MeuHinarioClient> m_client;
    std::unique_ptr<HymnSource> m_source;
    std::unique_ptr<PresentationHub> m_hub;
    std::unique_ptr<HymnRundownCues> m_cues;
};

QTEST_MAIN(TestRundownCues)
#include "tst_mh_rundowncues.moc"
