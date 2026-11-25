#include "FakeHost.h"

#include "Actions.h"
#include "HymnCommands.h"
#include "HymnalState.h"
#include "LibraryStore.h"
#include "MeuHinarioClient.h"
#include "MeuHinarioPlugin.h"
#include "PresentationHub.h"

#include <QTest>

using namespace fourclip;
using namespace fourclip::meuhinario;
using fourclip::plugincommon::test::FakeHost;

namespace {

// Sem rede: nenhum pedido sai.
class NoTransport final : public ApiTransport
{
public:
    void send(const ApiRequest &, const QObject *, TransportCallback) override {}
};

// Estrofe, refrão, estrofe (verse 0, 1 e 2), como no tst_mh_hub.
Hymn hymn(int id, int number, int hymnalId, const QString &hymnalName)
{
    Hymn value;
    value.id = id;
    value.number = number;
    value.name = QStringLiteral("Hino %1").arg(id);
    value.hymnalId = hymnalId;
    value.hymnalName = hymnalName;
    value.lyric = QStringLiteral("a1\na2\na3\na4\n\n*c1\n*c2\n\nb1\nb2\nb3\nb4");
    return value;
}

const QString Harpa = QStringLiteral("Harpa Cristã");
const QString Cantor = QStringLiteral("Cantor Cristão");

QVariantMap params(const QString &key, const QString &value)
{
    return {{key, value}};
}

} // namespace

// Ações com parâmetros do Meu Hinário (API do 4clip) e o "hymnal" que o plugin publica no state.
class TestCommands : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        m_host = std::make_unique<FakeHost>();
        m_store = std::make_unique<LibraryStore>(m_host->storagePath() + QStringLiteral("/library"));
        m_store->saveHymnals({{1, Harpa, Harpa, 2, false}, {2, Cantor, Cantor, 1, false}});
        m_store->upsertHymn(hymn(15, 15, 1, Harpa));
        m_store->upsertHymn(hymn(42, 42, 1, Harpa));
        m_store->upsertHymn(hymn(115, 15, 2, Cantor));
        m_client = std::make_unique<MeuHinarioClient>(&m_transport);
        m_source = std::make_unique<HymnSource>(m_client.get(), m_store.get());
        m_hub = std::make_unique<PresentationHub>(m_host.get(), m_source.get(), m_store.get(),
                                                  m_host->storagePath() + QStringLiteral("/frames"));
        m_commands = std::make_unique<HymnCommands>(m_hub.get(), m_store.get());
        m_host->addInput(1, {{QStringLiteral("setting"), 0}});
        m_hub->syncInputs();
    }

    void stanzaGoesToTheStanzaAndShowsTheLyrics()
    {
        m_hub->presentHymn(15);
        QVERIFY(m_hub->runAction(Actions::Stop, 1));
        QVERIFY(m_commands->run(Actions::Stanza, 1, params(Actions::ValueParam, QStringLiteral("2"))));
        QCOMPARE(currentVerse(), 2);
        QVERIFY(m_hub->inputView(1).value(QStringLiteral("visible")).toBool());
        QVERIFY(m_commands->run(Actions::Stanza, NoInput, params(Actions::ValueParam, QStringLiteral("CHORUS"))));
        QCOMPARE(currentVerse(), 1);
    }

    void stanzaThatDoesNotExistChangesNothing()
    {
        m_hub->presentHymn(15);
        for (const QString &value : {QStringLiteral("3"), QStringLiteral("0"), QStringLiteral("dois"), QString()})
            QVERIFY(!m_commands->run(Actions::Stanza, 1, params(Actions::ValueParam, value)));
        QCOMPARE(currentVerse(), 0);
    }

    void stanzaWithoutHymnFails()
    {
        QVERIFY(!m_commands->run(Actions::Stanza, 1, params(Actions::ValueParam, QStringLiteral("1"))));
    }

    void openPresentsByNumber()
    {
        QVERIFY(m_commands->run(Actions::Open, NoInput, params(Actions::NumberParam, QStringLiteral("42"))));
        QCOMPARE(m_hub->current().value(QStringLiteral("id")).toInt(), 42);
        QVERIFY(m_hub->current().value(QStringLiteral("visible")).toBool());
    }

    void unknownNumberOrTextIsRefused()
    {
        QVERIFY(!m_commands->run(Actions::Open, NoInput, params(Actions::NumberParam, QStringLiteral("99"))));
        QVERIFY(!m_commands->run(Actions::Open, NoInput, params(Actions::NumberParam, QStringLiteral("quinze"))));
        QVERIFY(!m_commands->run(Actions::QueueAdd, NoInput, params(Actions::NumberParam, QStringLiteral("-1"))));
        QVERIFY(m_hub->current().isEmpty());
    }

    // Número 15 existe nos dois hinários: o pedido escolhe; sem pedir, o do hino atual.
    void hymnalPicksBetweenHymnalsWithTheSameNumber()
    {
        QCOMPARE(m_commands->findHymn(QStringLiteral("15"), QStringLiteral("cantor cristão")), 115);
        QCOMPARE(m_commands->findHymn(QStringLiteral("15"), QStringLiteral("2")), 115);
        QCOMPARE(m_commands->findHymn(QStringLiteral("15"), Harpa), 15);
        QCOMPARE(m_commands->findHymn(QStringLiteral("42"), Cantor), 0);
        QCOMPARE(m_commands->findHymn(QStringLiteral("15"), {}), 15); // primeiro do repertório
        m_hub->presentHymn(115);
        QCOMPARE(m_commands->findHymn(QStringLiteral("15"), {}), 115); // o hinário do hino atual
    }

    // Digitado no celular como "015": é o hino 15.
    void leadingZerosFindTheHymn()
    {
        QCOMPARE(m_commands->findHymn(QStringLiteral("015"), {}), 15);
        QVERIFY(m_commands->run(Actions::Open, NoInput, params(Actions::NumberParam, QStringLiteral("042"))));
        QCOMPARE(m_hub->current().value(QStringLiteral("id")).toInt(), 42);
    }

    // Sem input, a apresentação principal (a do state), mesmo com outra no ar; com input, a dele.
    void withoutInputCommandsActOnTheMainPresentation()
    {
        m_host->addInput(2, {{QStringLiteral("setting"), 0}, {QStringLiteral("presentation"), QStringLiteral("stream")}});
        m_hub->syncInputs();
        m_host->onAir = {2};
        QVERIFY(m_commands->run(Actions::Open, NoInput, params(Actions::NumberParam, QStringLiteral("15"))));
        QCOMPARE(m_hub->inputView(1).value(QStringLiteral("hymn")).toMap().value(QStringLiteral("id")).toInt(), 15);
        QVERIFY(m_hub->inputView(2).value(QStringLiteral("hymn")).toMap().isEmpty());
        QVERIFY(m_commands->run(Actions::Stanza, NoInput, params(Actions::ValueParam, QStringLiteral("2"))));
        QCOMPARE(currentVerse(), 2);
        QCOMPARE(m_host->states.value(HymnalState::Key).value(QStringLiteral("input")).toInt(), 1);

        QVERIFY(m_commands->run(Actions::Open, 2, params(Actions::NumberParam, QStringLiteral("42"))));
        QCOMPARE(m_hub->inputView(2).value(QStringLiteral("hymn")).toMap().value(QStringLiteral("id")).toInt(), 42);
        QCOMPARE(m_hub->current().value(QStringLiteral("id")).toInt(), 15);
    }

    void queueAddAppendsOnceAndNextHymnFollows()
    {
        QVERIFY(m_commands->run(Actions::Open, NoInput, params(Actions::NumberParam, QStringLiteral("15"))));
        QVERIFY(m_commands->run(Actions::QueueAdd, NoInput, params(Actions::NumberParam, QStringLiteral("42"))));
        QVERIFY(m_commands->run(Actions::QueueAdd, NoInput, params(Actions::NumberParam, QStringLiteral("42"))));
        QCOMPARE(m_hub->queue().size(), 2);
        QVERIFY(m_hub->runAction(Actions::NextHymn, NoInput));
        QCOMPARE(m_hub->current().value(QStringLiteral("id")).toInt(), 42);
    }

    // Fila [15 (atual), 42, 115]: tira pela posição e muda a ordem; o state acompanha.
    void queueRemoveAndMoveChangeTheQueueAndTheState()
    {
        QVERIFY(m_commands->run(Actions::Open, NoInput, params(Actions::NumberParam, QStringLiteral("15"))));
        m_hub->enqueue(42);
        m_hub->enqueue(115);
        QVERIFY(m_commands->run(Actions::QueueMove, NoInput,
                                {{Actions::FromParam, QStringLiteral("2")}, {Actions::ToParam, QStringLiteral("0")}}));
        QCOMPARE(stateQueueNumbers(), (QList<int>{15, 15, 42}));
        QVERIFY(stateQueue().at(1).toMap().value(QStringLiteral("current")).toBool());
        QVERIFY(m_commands->run(Actions::QueueRemove, NoInput, params(Actions::IndexParam, QStringLiteral("2"))));
        QCOMPARE(stateQueueNumbers(), (QList<int>{15, 15}));
        QCOMPARE(m_hub->queue().size(), 2);
        // Mesma posição dentro da fila: nada muda e dá certo.
        QVERIFY(m_commands->run(Actions::QueueMove, NoInput,
                                {{Actions::FromParam, QStringLiteral("1")}, {Actions::ToParam, QStringLiteral("1")}}));
    }

    void queuePositionsThatDoNotExistAreRefused()
    {
        QVERIFY(m_commands->run(Actions::Open, NoInput, params(Actions::NumberParam, QStringLiteral("15"))));
        m_hub->enqueue(42);
        QVERIFY(!m_commands->run(Actions::QueueRemove, NoInput, params(Actions::IndexParam, QStringLiteral("0")))); // o atual
        for (const QString &index : {QStringLiteral("2"), QStringLiteral("-1"), QStringLiteral("um"), QString()})
            QVERIFY(!m_commands->run(Actions::QueueRemove, NoInput, params(Actions::IndexParam, index)));
        QVERIFY(!m_commands->run(Actions::QueueMove, NoInput,
                                 {{Actions::FromParam, QStringLiteral("0")}, {Actions::ToParam, QStringLiteral("5")}}));
        QVERIFY(!m_commands->run(Actions::QueueMove, NoInput,
                                 {{Actions::FromParam, QStringLiteral("3")}, {Actions::ToParam, QStringLiteral("3")}}));
        QVERIFY(!m_commands->run(Actions::QueueMove, NoInput, params(Actions::FromParam, QStringLiteral("1"))));
        QCOMPARE(stateQueueNumbers(), (QList<int>{15, 42}));
    }

    void withoutHymnalInputNothingOpens()
    {
        m_host->refs.clear();
        m_hub->syncInputs();
        QVERIFY(!m_commands->run(Actions::Open, NoInput, params(Actions::NumberParam, QStringLiteral("15"))));
        QVERIFY(!m_commands->run(Actions::QueueAdd, NoInput, params(Actions::NumberParam, QStringLiteral("15"))));
        QVERIFY(!m_commands->run(Actions::QueueRemove, NoInput, params(Actions::IndexParam, QStringLiteral("0"))));
    }

    void unknownActionIsRefused()
    {
        QVERIFY(!m_commands->run(Actions::Next, NoInput, params(Actions::ValueParam, QStringLiteral("1"))));
    }

    // O state da API: hino, estrofe, letra oculta e fila da apresentação principal.
    void publishesTheHymnalState()
    {
        QVariantMap state = m_host->states.value(HymnalState::Key);
        QCOMPARE(state.value(QStringLiteral("presentation")).toString(), QStringLiteral("main"));
        QVERIFY(state.value(QStringLiteral("number")).isNull());
        QVERIFY(state.value(QStringLiteral("hidden")).toBool());
        QVERIFY(state.value(QStringLiteral("queue")).toList().isEmpty());

        m_hub->presentHymn(15);
        m_hub->enqueue(42);
        QVERIFY(m_commands->run(Actions::Stanza, 1, params(Actions::ValueParam, QStringLiteral("2"))));
        state = m_host->states.value(HymnalState::Key);
        QCOMPARE(state.value(QStringLiteral("hymnal")).toString(), Harpa);
        QCOMPARE(state.value(QStringLiteral("number")).toInt(), 15);
        QCOMPARE(state.value(QStringLiteral("title")).toString(), QStringLiteral("Hino 15"));
        QCOMPARE(state.value(QStringLiteral("stanza")).toInt(), 2);
        QCOMPARE(state.value(QStringLiteral("stanzas")).toInt(), 2);
        QCOMPARE(state.value(QStringLiteral("text")).toString(), QStringLiteral("b1"));
        QCOMPARE(state.value(QStringLiteral("lines")).toString(), QStringLiteral("b1\nb2\nb3\nb4"));
        QCOMPARE(state.value(QStringLiteral("input")).toInt(), 1);
        QVERIFY(!state.value(QStringLiteral("chorus")).toBool());
        QVERIFY(!state.value(QStringLiteral("hidden")).toBool());
        const QVariantList queue = state.value(QStringLiteral("queue")).toList();
        QCOMPARE(queue.size(), 2);
        QVERIFY(queue.at(0).toMap().value(QStringLiteral("current")).toBool());
        QCOMPARE(queue.at(1).toMap().value(QStringLiteral("number")).toInt(), 42);
        QVERIFY(!queue.at(1).toMap().value(QStringLiteral("current")).toBool());

        QVERIFY(m_hub->runAction(Actions::Stop, NoInput));
        QVERIFY(m_host->states.value(HymnalState::Key).value(QStringLiteral("hidden")).toBool());
    }

    // Publicar a cada tela não relê os pacotes do disco: a fila sai da memória.
    void queueStateDoesNotRereadTheDiskOnEveryScreen()
    {
        m_hub->presentHymn(15);
        m_hub->enqueue(42);
        QVERIFY(m_store->removeHymn(42)); // se o state relesse o disco, o 42 viraria nulo
        QVERIFY(m_hub->runAction(Actions::Next, 1));
        const QVariantList queue = m_host->states.value(HymnalState::Key).value(QStringLiteral("queue")).toList();
        QCOMPARE(queue.size(), 2);
        QCOMPARE(queue.at(1).toMap().value(QStringLiteral("number")).toInt(), 42);
        m_hub->redrawAll(); // o cache em disco mudou: agora sim relê
        QVERIFY(m_host->states.value(HymnalState::Key).value(QStringLiteral("queue")).toList().at(1).toMap()
                    .value(QStringLiteral("number")).isNull());
    }

    void stateGoesAwayWithTheLastHymnalInput()
    {
        QVERIFY(m_host->states.contains(HymnalState::Key));
        m_host->refs.clear();
        m_hub->syncInputs();
        QVERIFY(!m_host->states.contains(HymnalState::Key));
    }

    // O plugin registra as ações com parâmetros (só para a API) e as leva ao HymnCommands.
    void pluginRegistersAndRunsTheApiActions()
    {
        qputenv("FOURCLIP_MEUHINARIO_URL", "http://127.0.0.1:9"); // nenhum pedido sai da máquina
        FakeHost host;
        MeuHinarioPlugin plugin;
        plugin.activate(host);
        const auto parametersOf = [&host](const QString &id) {
            for (const plugin::Action &action : host.actions) {
                if (action.id == id)
                    return action.parameters;
            }
            return QStringList{QStringLiteral("ausente")};
        };
        QCOMPARE(parametersOf(Actions::Stanza), QStringList{Actions::ValueParam});
        QCOMPARE(parametersOf(Actions::Open), (QStringList{Actions::NumberParam, Actions::HymnalParam}));
        QVERIFY(parametersOf(Actions::QueueAdd).contains(Actions::NumberParam));
        QVERIFY(parametersOf(Actions::Next).isEmpty());
        QCOMPARE(parametersOf(Actions::QueueRemove), QStringList{Actions::IndexParam});
        QCOMPARE(parametersOf(Actions::QueueMove), (QStringList{Actions::FromParam, Actions::ToParam}));
        const auto remote = [&host](const QString &id) {
            return std::any_of(host.actions.cbegin(), host.actions.cend(),
                               [&id](const plugin::Action &action) { return action.id == id && action.remote; });
        };
        QVERIFY(remote(Actions::Next));
        QVERIFY(remote(Actions::Stanza));
        QVERIFY(!remote(Actions::OpenWindow)); // janela só na frente do computador
        // Sem input Hinário, nada a fazer; sem parâmetros, é a ação comum.
        QVERIFY(!plugin.runActionWith(Actions::Open, NoInput, params(Actions::NumberParam, QStringLiteral("15"))));
        QVERIFY(plugin.runActionWith(Actions::OpenWindow, NoInput, {}));
        // Parâmetro a mais numa ação sem parâmetros: ignorado, a ação roda.
        host.addInput(1, {{QStringLiteral("setting"), 0}});
        plugin.inputsChanged();
        QVERIFY(plugin.runActionWith(Actions::Toggle, NoInput, params(Actions::ValueParam, QStringLiteral("1"))));
        // A busca é uma consulta (FourclipPlugin::query), não uma ação; outras consultas: nullopt.
        const std::optional<QVariantMap> answer = plugin.query(Actions::Search, params(Actions::QueryParam, QStringLiteral("x")));
        QVERIFY(answer && answer->value(QStringLiteral("results")).toList().isEmpty()); // cache vazio
        QVERIFY(!plugin.query(QStringLiteral("meuhinario.other"), {}));
        plugin.deactivate();
        QVERIFY(!plugin.query(Actions::Search, params(Actions::QueryParam, QStringLiteral("x"))));
        QVERIFY(!plugin.runActionWith(Actions::Open, NoInput, params(Actions::NumberParam, QStringLiteral("15"))));
    }

private:
    QVariantList stateQueue() const
    {
        return m_host->states.value(HymnalState::Key).value(QStringLiteral("queue")).toList();
    }
    QList<int> stateQueueNumbers() const
    {
        QList<int> numbers;
        for (const QVariant &item : stateQueue())
            numbers.append(item.toMap().value(QStringLiteral("number")).toInt());
        return numbers;
    }

    int currentVerse() const
    {
        const QVariantMap view = m_hub->inputView(1);
        const QVariantList slides = view.value(QStringLiteral("slides")).toList();
        return slides.value(view.value(QStringLiteral("index")).toInt()).toMap().value(QStringLiteral("verse")).toInt();
    }

    NoTransport m_transport;
    std::unique_ptr<FakeHost> m_host;
    std::unique_ptr<LibraryStore> m_store;
    std::unique_ptr<MeuHinarioClient> m_client;
    std::unique_ptr<HymnSource> m_source;
    std::unique_ptr<PresentationHub> m_hub;
    std::unique_ptr<HymnCommands> m_commands;
};

QTEST_MAIN(TestCommands)
#include "tst_mh_commands.moc"
