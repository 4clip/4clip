#include "ApiTestRig.h"

#include "PluginInput.h"
#include "FourclipPlugin.h"

#include <QJsonArray>
#include <QTest>

using namespace fourclip;
using namespace fourclip::test;

namespace {

const QString HymnalPluginId = QStringLiteral("br.com.meuhinario");

// Um Meu Hinário de mentira, com os mesmos ids de ação: guarda o que a API pediu e publica o
// "hymnal" quando o teste manda. O de verdade tem testes próprios (plugins/meuhinario/tests).
class HymnalStub final : public plugin::FourclipPlugin
{
public:
    struct Call
    {
        QString action;
        InputId input = NoInput;
        QVariantMap params;
    };

    plugin::Manifest manifest() const override
    {
        plugin::Manifest manifest;
        manifest.id = HymnalPluginId;
        manifest.name = QStringLiteral("Meu Hinário");
        manifest.version = QStringLiteral("1.0");
        return manifest;
    }
    void activate(plugin::PluginHost &host) override
    {
        m_host = &host;
        const auto add = [&host](const char *id, QStringList parameters = {}) {
            host.registerAction({QString::fromLatin1(id), QString::fromLatin1(id), {}, std::move(parameters), true});
        };
        for (const char *id : {"meuhinario.next", "meuhinario.previous", "meuhinario.first", "meuhinario.present",
                               "meuhinario.stop", "meuhinario.toggle", "meuhinario.nextHymn", "meuhinario.previousHymn"})
            add(id);
        add("meuhinario.stanza", {QStringLiteral("value")});
        add("meuhinario.open", {QStringLiteral("number"), QStringLiteral("hymnal")});
        add("meuhinario.queueAdd", {QStringLiteral("number"), QStringLiteral("hymnal")});
        add("meuhinario.queueRemove", {QStringLiteral("index")});
        add("meuhinario.queueMove", {QStringLiteral("from"), QStringLiteral("to")});
        host.registerAction({QStringLiteral("meuhinario.openWindow"), {}, {}, {}, false}); // só no computador
    }
    void deactivate() override { m_host = nullptr; }
    bool runAction(const QString &actionId, InputId input) override
    {
        calls.append({actionId, input, {}});
        return accept;
    }
    bool runActionWith(const QString &actionId, InputId input, const QVariantMap &params) override
    {
        calls.append({actionId, input, params});
        return accept;
    }

    std::optional<QVariantMap> query(const QString &queryId, const QVariantMap &params) override
    {
        if (queryId != QStringLiteral("meuhinario.search"))
            return std::nullopt;
        queries.append(params);
        const QVariantMap found{{QStringLiteral("hymnal"), QStringLiteral("Harpa Cristã")},
                                {QStringLiteral("number"), 15},
                                {QStringLiteral("title"), QStringLiteral("Conversão")}};
        return QVariantMap{{QStringLiteral("results"), QVariantList{found}}};
    }

    bool publish(const QString &key, const QVariantMap &state) { return m_host && m_host->publishState(key, state); }

    QList<Call> calls;
    QList<QVariantMap> queries;
    bool accept = true;

private:
    plugin::PluginHost *m_host = nullptr;
};

// Fila [15 (aberto), 42]: o que o state.hymnal.queue mostra.
QVariantMap stateWithQueue()
{
    const auto item = [](int number, bool current) {
        return QVariantMap{{QStringLiteral("number"), number}, {QStringLiteral("current"), current}};
    };
    return {{QStringLiteral("presentation"), QStringLiteral("main")},
            {QStringLiteral("queue"), QVariantList{item(15, true), item(42, false)}}};
}

QVariantMap hymnalState(int stanza, bool hidden)
{
    return {{QStringLiteral("presentation"), QStringLiteral("main")},
            {QStringLiteral("hymnal"), QStringLiteral("Harpa Cristã")},
            {QStringLiteral("number"), 15},
            {QStringLiteral("stanza"), stanza},
            {QStringLiteral("hidden"), hidden},
            {QStringLiteral("queue"), QVariantList{QVariantMap{{QStringLiteral("number"), 15}}}}};
}

} // namespace

// Ações de plugin pela API: PluginAction, as funções do hinário (HymnNext, HymnStanza…), o
// "hymnal" no state e o evento dele; plugin desativado responde not_available.
class TestApiPlugins : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<ApiTestRig> rig;
    HymnalStub *stub = nullptr;

    ApiResult run(const QString &name, const ApiParams &params = {})
    {
        return rig->functions->execute(name, params, allApiPermissions());
    }

    // Um input Hinário do plugin na grade (o PluginRegistry só deixa ações em inputs dele).
    InputId addHymnalInput()
    {
        Input input;
        input.id = 50;
        input.name = QStringLiteral("Hinário 1");
        input.kind = InputKind::Plugin;
        input.settings = PluginInput::settingsFor(HymnalPluginId, QStringLiteral("hymnal"));
        QList<Input> all = rig->inputs->inputs();
        all.append(input);
        rig->inputs->setInputs(all);
        return input.id;
    }

private slots:
    void init()
    {
        rig = std::make_unique<ApiTestRig>();
        auto owned = std::make_unique<HymnalStub>();
        stub = owned.get();
        rig->plugins->add(std::move(owned));
        rig->plugins->activate(HymnalPluginId);
    }
    void cleanup() { rig.reset(); }

    void hymnFunctionsRunThePluginActions_data()
    {
        QTest::addColumn<QString>("function");
        QTest::addColumn<QString>("action");
        const QList<std::pair<const char *, const char *>> table{
            {"HymnNext", "meuhinario.next"},         {"HymnPrevious", "meuhinario.previous"},
            {"HymnFirst", "meuhinario.first"},       {"HymnShow", "meuhinario.present"},
            {"HymnHide", "meuhinario.stop"},         {"HymnToggle", "meuhinario.toggle"},
            {"HymnQueueNext", "meuhinario.nextHymn"}, {"HymnQueuePrevious", "meuhinario.previousHymn"},
        };
        for (const auto &[function, action] : table)
            QTest::newRow(function) << QString::fromLatin1(function) << QString::fromLatin1(action);
    }
    void hymnFunctionsRunThePluginActions()
    {
        QFETCH(QString, function);
        QFETCH(QString, action);
        QVERIFY(run(function).ok);
        QCOMPARE(stub->calls.size(), 1);
        QCOMPARE(stub->calls.constFirst().action, action);
        QCOMPARE(stub->calls.constFirst().input, NoInput);
        QVERIFY(stub->calls.constFirst().params.isEmpty());
        QCOMPARE(int(*rig->functions->permissionOf(function)), int(ApiPermission::Inputs));
    }

    void stanzaOpenAndQueueAddPassTheirParameters()
    {
        QVERIFY(run(QStringLiteral("HymnStanza"), {{QStringLiteral("value"), QStringLiteral(" 2 ")}}).ok);
        QVERIFY(run(QStringLiteral("hymnopen"), {{QStringLiteral("number"), QStringLiteral("15")},
                                                 {QStringLiteral("hymnal"), QStringLiteral("Harpa Cristã")},
                                                 {QStringLiteral("extra"), QStringLiteral("x")}}).ok);
        QVERIFY(run(QStringLiteral("HymnQueueAdd"), {{QStringLiteral("number"), QStringLiteral("42")}}).ok);
        QCOMPARE(stub->calls.size(), 3);
        QCOMPARE(stub->calls.at(0).action, QStringLiteral("meuhinario.stanza"));
        QCOMPARE(stub->calls.at(0).params, (QVariantMap{{QStringLiteral("value"), QStringLiteral("2")}}));
        QCOMPARE(stub->calls.at(1).params, (QVariantMap{{QStringLiteral("number"), QStringLiteral("15")},
                                                        {QStringLiteral("hymnal"), QStringLiteral("Harpa Cristã")}}));
        QCOMPARE(stub->calls.at(2).params, (QVariantMap{{QStringLiteral("number"), QStringLiteral("42")}}));
    }

    void missingRequiredParameterFailsWithoutCallingThePlugin()
    {
        const ApiResult stanza = run(QStringLiteral("HymnStanza"));
        QVERIFY(!stanza.ok);
        QCOMPARE(stanza.error, QStringLiteral("Esta função precisa do parâmetro value."));
        QVERIFY(!run(QStringLiteral("HymnOpen"), {{QStringLiteral("number"), QStringLiteral(" ")}}).ok);
        QVERIFY(stub->calls.isEmpty());
    }

    void pluginRefusalBecomesAClearError()
    {
        stub->accept = false;
        const ApiResult open = run(QStringLiteral("HymnOpen"), {{QStringLiteral("number"), QStringLiteral("999")}});
        QVERIFY(!open.ok);
        QVERIFY(open.code.isEmpty());
        QVERIFY2(open.error.startsWith(QStringLiteral("Hino 999 não encontrado")), qPrintable(open.error));
        QCOMPARE(run(QStringLiteral("HymnQueueNext")).error, QStringLiteral("Não há próximo hino na fila."));
    }

    void inputParameterChoosesTheHymnalInput()
    {
        const InputId hymnal = addHymnalInput();
        QVERIFY(run(QStringLiteral("HymnNext"), {{QStringLiteral("input"), QStringLiteral("id:50")}}).ok);
        QCOMPARE(stub->calls.constLast().input, hymnal);
        const ApiResult missing = run(QStringLiteral("HymnNext"), {{QStringLiteral("input"), QStringLiteral("id:99")}});
        QCOMPARE(missing.error, QStringLiteral("Input não encontrado: id:99"));
        // Um input que não é do plugin: o registro recusa, a função diz que não havia o que fazer.
        QVERIFY(!run(QStringLiteral("HymnNext"), {{QStringLiteral("input"), QStringLiteral("1")}}).ok);
    }

    void pluginActionRunsAnyActionWithItsParameters()
    {
        QVERIFY(run(QStringLiteral("PluginAction"), {{QStringLiteral("action"), QStringLiteral("meuhinario.next")}}).ok);
        QVERIFY(stub->calls.constLast().params.isEmpty());
        QVERIFY(run(QStringLiteral("PluginAction"), {{QStringLiteral("action"), QStringLiteral("meuhinario.stanza")},
                                                     {QStringLiteral("value"), QStringLiteral("chorus")}}).ok);
        QCOMPARE(stub->calls.constLast().params, (QVariantMap{{QStringLiteral("value"), QStringLiteral("chorus")}}));
        QVERIFY(!run(QStringLiteral("PluginAction")).ok);
        // Parâmetro que a ação não declara não vai ao plugin.
        QVERIFY(run(QStringLiteral("PluginAction"), {{QStringLiteral("action"), QStringLiteral("meuhinario.next")},
                                                     {QStringLiteral("value"), QStringLiteral("1")}}).ok);
        QVERIFY(stub->calls.constLast().params.isEmpty());
        const ApiResult unknown = run(QStringLiteral("PluginAction"), {{QStringLiteral("action"), QStringLiteral("biblia.next")}});
        QCOMPARE(unknown.code, QStringLiteral("not_available"));
    }

    // Ação que o plugin não liberou para a API (abrir janela no computador do operador).
    void localOnlyActionsAreRefused()
    {
        const ApiResult window =
            run(QStringLiteral("PluginAction"), {{QStringLiteral("action"), QStringLiteral("meuhinario.openWindow")}});
        QVERIFY(!window.ok);
        QVERIFY(window.code.isEmpty());
        QVERIFY(stub->calls.isEmpty());
    }

    // Sem `input`, as Hymn* agem no input do state.hymnal (o que o app mostra); PluginAction,
    // não (o plugin escolhe).
    void hymnFunctionsFollowThePublishedState()
    {
        const InputId hymnal = addHymnalInput();
        QVariantMap state = hymnalState(1, false);
        state.insert(QStringLiteral("input"), hymnal);
        QVERIFY(stub->publish(QStringLiteral("hymnal"), state));
        QVERIFY(run(QStringLiteral("HymnStanza"), {{QStringLiteral("value"), QStringLiteral("2")}}).ok);
        QCOMPARE(stub->calls.constLast().input, hymnal);
        QVERIFY(run(QStringLiteral("PluginAction"), {{QStringLiteral("action"), QStringLiteral("meuhinario.next")}}).ok);
        QCOMPARE(stub->calls.constLast().input, NoInput);
    }

    void inactivePluginAnswersNotAvailable()
    {
        rig->plugins->deactivate(HymnalPluginId);
        const ApiResult next = run(QStringLiteral("HymnNext"));
        QVERIFY(!next.ok);
        QCOMPARE(next.code, QStringLiteral("not_available"));
        QCOMPARE(next.toJson().value(QStringLiteral("code")).toString(), QStringLiteral("not_available"));
        QVERIFY(stub->calls.isEmpty());
    }

    // Pelo HTTP também (400 com o code).
    void httpRunsHymnFunctions()
    {
        QNetworkReply *reply = rig->get(QStringLiteral("/api/v1/function?name=HymnStanza&value=3"), rig->token->value());
        QCOMPARE(ApiTestRig::status(reply), 200);
        QCOMPARE(stub->calls.constLast().params.value(QStringLiteral("value")).toString(), QStringLiteral("3"));
        rig->plugins->deactivate(HymnalPluginId);
        reply = rig->get(QStringLiteral("/api/v1/function?name=HymnNext"), rig->token->value());
        QCOMPARE(ApiTestRig::status(reply), 400);
        QCOMPARE(ApiTestRig::parse(QString::fromUtf8(reply->readAll())).value(QStringLiteral("code")).toString(),
                 QStringLiteral("not_available"));
    }

    // HymnSearch: consulta (permissão Leitura) que devolve os resultados do plugin na resposta.
    void hymnSearchReturnsThePluginResults()
    {
        const ApiResult found = rig->functions->execute(
            QStringLiteral("HymnSearch"),
            {{QStringLiteral("query"), QStringLiteral(" graça ")}, {QStringLiteral("hymnal"), QStringLiteral("Harpa")},
             {QStringLiteral("limit"), QStringLiteral("80")}},
            ApiPermissions(ApiPermission::Read));
        QVERIFY2(found.ok, qPrintable(found.error));
        QCOMPARE(stub->queries.size(), 1);
        QCOMPARE(stub->queries.constFirst(), (QVariantMap{{QStringLiteral("query"), QStringLiteral("graça")},
                                                          {QStringLiteral("hymnal"), QStringLiteral("Harpa")},
                                                          {QStringLiteral("limit"), QStringLiteral("80")}})); // o plugin corta
        const QJsonObject json = found.toJson();
        QVERIFY(json.value(QStringLiteral("ok")).toBool());
        const QJsonObject first = json.value(QStringLiteral("results")).toArray().first().toObject();
        QCOMPARE(first.value(QStringLiteral("number")).toInt(), 15);
        QCOMPARE(first.value(QStringLiteral("title")).toString(), QStringLiteral("Conversão"));
        QCOMPARE(int(*rig->functions->permissionOf(QStringLiteral("hymnsearch"))), int(ApiPermission::Read));
        QVERIFY(stub->calls.isEmpty());
    }

    void hymnSearchValidatesQueryAndLimit()
    {
        QCOMPARE(run(QStringLiteral("HymnSearch")).error, QStringLiteral("Esta função precisa do parâmetro query."));
        for (const QString &limit : {QStringLiteral("0"), QStringLiteral("dez"), QString()}) {
            const ApiResult refused =
                run(QStringLiteral("HymnSearch"), {{QStringLiteral("query"), QStringLiteral("x")}, {QStringLiteral("limit"), limit}});
            QCOMPARE(refused.error, QStringLiteral("O parâmetro limit tem que ser um número inteiro a partir de 1."));
        }
        QVERIFY(stub->queries.isEmpty());
        QVERIFY(run(QStringLiteral("HymnSearch"), {{QStringLiteral("query"), QStringLiteral("x")}}).ok);
        QVERIFY(!stub->queries.constFirst().contains(QStringLiteral("limit"))); // padrão no plugin
        rig->plugins->deactivate(HymnalPluginId);
        QCOMPARE(run(QStringLiteral("HymnSearch"), {{QStringLiteral("query"), QStringLiteral("x")}}).code,
                 QStringLiteral("not_available"));
    }

    // No WebSocket, os resultados vêm no "result" da função.
    void hymnSearchAnswersInTheWebSocketResult()
    {
        const QJsonObject reply = rig->protocol->reply(
            R"({"type":"function","id":"7","name":"HymnSearch","params":{"query":"conv","limit":5}})",
            ApiPermissions(ApiPermission::Read));
        QCOMPARE(reply.value(QStringLiteral("type")).toString(), QStringLiteral("result"));
        QVERIFY(reply.value(QStringLiteral("ok")).toBool());
        QCOMPARE(reply.value(QStringLiteral("results")).toArray().size(), 1);
        QCOMPARE(stub->queries.constFirst().value(QStringLiteral("limit")).toString(), QStringLiteral("5"));
    }

    void hymnSearchOverHttp()
    {
        QNetworkReply *reply =
            rig->get(QStringLiteral("/api/v1/function?name=HymnSearch&query=gra%C3%A7a"), rig->token->value());
        QCOMPARE(ApiTestRig::status(reply), 200);
        const QJsonObject json = ApiTestRig::parse(QString::fromUtf8(reply->readAll()));
        QCOMPARE(json.value(QStringLiteral("results")).toArray().size(), 1);
        QCOMPARE(stub->queries.constFirst().value(QStringLiteral("query")).toString(), QStringLiteral("graça"));
    }

    void queueRemoveAndMovePassThePositions()
    {
        QVERIFY(stub->publish(QStringLiteral("hymnal"), stateWithQueue()));
        QVERIFY(run(QStringLiteral("HymnQueueRemove"), {{QStringLiteral("index"), QStringLiteral(" 1 ")}}).ok);
        QVERIFY(run(QStringLiteral("HymnQueueMove"), {{QStringLiteral("from"), QStringLiteral("1")},
                                                      {QStringLiteral("to"), QStringLiteral("0")}}).ok);
        QCOMPARE(stub->calls.size(), 2);
        QCOMPARE(stub->calls.at(0).action, QStringLiteral("meuhinario.queueRemove"));
        QCOMPARE(stub->calls.at(0).params, (QVariantMap{{QStringLiteral("index"), QStringLiteral("1")}}));
        QCOMPARE(stub->calls.at(1).action, QStringLiteral("meuhinario.queueMove"));
        QCOMPARE(stub->calls.at(1).params, (QVariantMap{{QStringLiteral("from"), QStringLiteral("1")},
                                                        {QStringLiteral("to"), QStringLiteral("0")}}));
        QCOMPARE(int(*rig->functions->permissionOf(QStringLiteral("hymnqueuemove"))), int(ApiPermission::Inputs));
    }

    // Contra o state.hymnal.queue: o erro diz o motivo e o plugin nem é chamado.
    void queuePositionsAreValidatedWithAClearError()
    {
        QVERIFY(stub->publish(QStringLiteral("hymnal"), stateWithQueue()));
        const auto error = [this](const QString &function, const ApiParams &params) { return run(function, params).error; };
        const QString remove = QStringLiteral("HymnQueueRemove");
        const QString move = QStringLiteral("HymnQueueMove");
        QCOMPARE(error(remove, {{QStringLiteral("index"), QStringLiteral("2")}}),
                 QStringLiteral("A posição 2 não existe: a fila do Hinário tem 2 hinos (posições 0 a 1)."));
        QCOMPARE(error(remove, {{QStringLiteral("index"), QStringLiteral("-1")}}),
                 QStringLiteral("O parâmetro index tem que ser uma posição da fila: um número inteiro a partir de 0."));
        QCOMPARE(error(move, {{QStringLiteral("from"), QStringLiteral("0")}}), QStringLiteral("Esta função precisa do parâmetro to."));
        QCOMPARE(error(move, {{QStringLiteral("from"), QStringLiteral("0")}, {QStringLiteral("to"), QStringLiteral("9")}}),
                 QStringLiteral("A posição 9 não existe: a fila do Hinário tem 2 hinos (posições 0 a 1)."));
        QVERIFY(stub->calls.isEmpty());
    }

    // O app manda input=state.hymnal.input: é a mesma fila, e o erro diz o motivo. `input=` vazio
    // vale como ausente.
    void inputOfTheStateKeepsTheClearPositionError()
    {
        const InputId hymnal = addHymnalInput();
        QVariantMap state = stateWithQueue();
        state.insert(QStringLiteral("input"), hymnal);
        QVERIFY(stub->publish(QStringLiteral("hymnal"), state));
        const QString outOfQueue = QStringLiteral("A posição 9 não existe: a fila do Hinário tem 2 hinos (posições 0 a 1).");
        for (const QString &input : {QStringLiteral("id:50"), QString()}) {
            const ApiParams params{{QStringLiteral("from"), QStringLiteral("0")},
                                   {QStringLiteral("to"), QStringLiteral("9")},
                                   {QStringLiteral("input"), input}};
            QCOMPARE(run(QStringLiteral("HymnQueueMove"), params).error, outOfQueue);
        }
        QVERIFY(stub->calls.isEmpty());
    }

    // O hino aberto não sai da fila: regra do plugin; a API só repassa a recusa dele.
    void openHymnRuleStaysInThePlugin()
    {
        QVERIFY(stub->publish(QStringLiteral("hymnal"), stateWithQueue()));
        stub->accept = false;
        QCOMPARE(run(QStringLiteral("HymnQueueRemove"), {{QStringLiteral("index"), QStringLiteral("0")}}).error,
                 QStringLiteral("Não foi possível tirar da fila a posição 0: ela não existe ou é o hino aberto."));
        QCOMPARE(stub->calls.size(), 1);
    }

    // Com input de outra apresentação, o erro do plugin cita as duas posições do HymnQueueMove.
    void moveRefusalNamesBothPositions()
    {
        QVERIFY(stub->publish(QStringLiteral("hymnal"), stateWithQueue())); // sem input: outra fila
        addHymnalInput();
        stub->accept = false;
        const ApiParams params{{QStringLiteral("from"), QStringLiteral("0")},
                               {QStringLiteral("to"), QStringLiteral("9")},
                               {QStringLiteral("input"), QStringLiteral("id:50")}};
        QCOMPARE(run(QStringLiteral("HymnQueueMove"), params).error,
                 QStringLiteral("Não foi possível mover o hino da posição 0 para a 9: uma das duas não existe na fila."));
    }

    // Sem state (ou com `input` de outra apresentação), só o formato; o plugin recusa o resto.
    void withoutKnownQueueThePluginDecides()
    {
        QVERIFY(run(QStringLiteral("HymnQueueRemove"), {{QStringLiteral("index"), QStringLiteral("7")}}).ok);
        stub->accept = false;
        QCOMPARE(run(QStringLiteral("HymnQueueRemove"), {{QStringLiteral("index"), QStringLiteral("7")}}).error,
                 QStringLiteral("Não foi possível tirar da fila a posição 7: ela não existe ou é o hino aberto."));
        QVERIFY(!run(QStringLiteral("HymnQueueRemove"), {{QStringLiteral("index"), QStringLiteral("x")}}).ok);
        QCOMPARE(stub->calls.size(), 2);
    }

    void actionsWithParametersStayOutOfShortcuts()
    {
        QStringList ids;
        for (const PluginActions::Info &info : rig->plugins->actionList())
            ids.append(info.id);
        QVERIFY(ids.contains(QStringLiteral("meuhinario.next")));
        QVERIFY(!ids.contains(QStringLiteral("meuhinario.stanza")));
        QVERIFY(rig->plugins->hasAction(QStringLiteral("meuhinario.stanza")));
    }

    // state.hymnal e o evento "hymnal" (só quando muda; null quando o plugin sai).
    void hymnalStateAndEvent()
    {
        QVERIFY(!rig->state->state().contains(QStringLiteral("hymnal")));
        QWebSocket *client = rig->authenticatedClient();
        QSignalSpy received(client, &QWebSocket::textMessageReceived);
        QVERIFY(stub->publish(QStringLiteral("hymnal"), hymnalState(1, false)));
        QVERIFY(received.wait(ApiTestRig::WaitMs));
        QJsonObject event = ApiTestRig::parse(received.constLast().first().toString());
        QCOMPARE(event.value(QStringLiteral("event")).toString(), QStringLiteral("hymnal"));
        QCOMPARE(event.value(QStringLiteral("data")).toObject().value(QStringLiteral("hymnal")).toObject()
                     .value(QStringLiteral("number")).toInt(), 15);
        QCOMPARE(rig->state->state().value(QStringLiteral("hymnal")).toObject().value(QStringLiteral("stanza")).toInt(), 1);

        QVERIFY(stub->publish(QStringLiteral("hymnal"), hymnalState(1, false))); // igual: sem evento
        QVERIFY(stub->publish(QStringLiteral("hymnal"), hymnalState(2, true)));
        QVERIFY(received.wait(ApiTestRig::WaitMs));
        QCOMPARE(received.size(), 2);
        event = ApiTestRig::parse(received.constLast().first().toString());
        QVERIFY(event.value(QStringLiteral("data")).toObject().value(QStringLiteral("hymnal")).toObject()
                    .value(QStringLiteral("hidden")).toBool());

        rig->plugins->deactivate(HymnalPluginId);
        QVERIFY(received.wait(ApiTestRig::WaitMs));
        event = ApiTestRig::parse(received.constLast().first().toString());
        QVERIFY(event.value(QStringLiteral("data")).toObject().value(QStringLiteral("hymnal")).isNull());
        QVERIFY(!rig->state->state().contains(QStringLiteral("hymnal")));
    }

    void pluginCannotPublishAFourclipField()
    {
        QVERIFY(!stub->publish(QStringLiteral("program"), {{QStringLiteral("x"), 1}}));
        QVERIFY(!stub->publish(QStringLiteral("project"), {{QStringLiteral("x"), 1}}));
        QVERIFY(!stub->publish(QStringLiteral("Hymnal"), {{QStringLiteral("x"), 1}}));
        QVERIFY(!stub->publish(QStringLiteral("hymn.changed"), {{QStringLiteral("x"), 1}}));
        QVERIFY(!stub->publish(QStringLiteral("hymnal"), {{QStringLiteral("x"), QVariant::fromValue(QSize(1, 1))}}));
        QCOMPARE(rig->state->state().value(QStringLiteral("program")).toObject().value(QStringLiteral("id")).toInt(), 1);
    }
};

QTEST_MAIN(TestApiPlugins)
#include "tst_apiplugins.moc"
